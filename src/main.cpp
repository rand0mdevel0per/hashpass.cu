#include "miner.h"
#include <iostream>
#include <fstream>
#include <csignal>
#include <cstring>
#include <iomanip>
#include <chrono>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#endif

// 全局矿工指针（用于信号处理）
static Argon2GPUMiner* g_miner = nullptr;
static bool g_running = true;

// 信号处理函数
void signalHandler(int signal) {
    std::cout << "\n[信号] 收到中断信号，正在停止..." << std::endl;
    g_running = false;
    if (g_miner) {
        g_miner->stop();
    }
}

// 清屏并移动光标
void clearScreen() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD Position = {0, 0};
    SetConsoleCursorPosition(hOut, Position);
#else
    std::cout << "\033[2J\033[H";
#endif
}

// 打印实时统计（覆盖模式）
void printRealtimeStats(const MiningStats& stats, const std::string& seed, uint32_t difficulty) {
    static bool first_run = true;
    
    if (!first_run) {
        // 移动光标到顶部
        clearScreen();
    }
    first_run = false;
    
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration<double>(now - stats.start_time).count();
    
    std::cout << "╔══════════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║            Argon2d GPU Miner - 实时状态                      ║" << std::endl;
    std::cout << "╠══════════════════════════════════════════════════════════════╣" << std::endl;
    std::cout << "║ Seed: " << std::left << std::setw(51) << seed << "║" << std::endl;
    std::cout << "║ 难度: " << std::setw(4) << difficulty << " bits" << std::setw(40) << "" << "║" << std::endl;
    std::cout << "╠══════════════════════════════════════════════════════════════╣" << std::endl;
    std::cout << "║ 运行时间: " << std::setw(8) << std::fixed << std::setprecision(1) << elapsed << " 秒" 
              << std::setw(37) << "" << "║" << std::endl;
    std::cout << "║ 当前Nonce: " << std::setw(15) << stats.current_nonce 
              << std::setw(33) << "" << "║" << std::endl;
    std::cout << "║ 总哈希数: " << std::setw(15) << stats.total_hashes 
              << std::setw(34) << "" << "║" << std::endl;
    std::cout << "╠══════════════════════════════════════════════════════════════╣" << std::endl;
    std::cout << "║ 瞬时哈希率: " << std::setw(12) << utils::formatHashRate(stats.current_hash_rate) 
              << std::setw(34) << "" << "║" << std::endl;
    std::cout << "║ 平均哈希率: " << std::setw(12) << utils::formatHashRate(stats.avg_hash_rate) 
              << std::setw(34) << "" << "║" << std::endl;
    std::cout << "╠══════════════════════════════════════════════════════════════╣" << std::endl;
    std::cout << "║ 最佳Hash前导零: " << std::setw(3) << stats.best_leading_zeros << " bits"
              << std::setw(37) << "" << "║" << std::endl;
    if (!stats.best_hash.empty()) {
        std::cout << "║ Best: " << std::setw(53) << stats.best_hash.substr(0, 48) + "..." << "║" << std::endl;
    }
    std::cout << "╚══════════════════════════════════════════════════════════════╝" << std::endl;
    std::cout << "按 Ctrl+C 停止挖矿..." << std::flush;
}

// 打印帮助信息
void printHelp(const char* program_name) {
    std::cout << "\n使用方法: " << program_name << " [选项]\n"
              << "\n选项:\n"
              << "  --visitor-id <id>      访客ID (必需)\n"
              << "  --token <token>        授权Token\n"
              << "  --api-url <url>        API地址 (默认: https://pow.147269358.xyz)\n"
              << "  --batch <size>         GPU批处理大小 (默认: 128)\n"
              << "  --device <id>          GPU设备ID (默认: 0)\n"
              << "  --start <nonce>        起始nonce (默认: 0)\n"
              << "  --poll <seconds>       API轮询间隔秒数 (默认: 30)\n"
              << "  --no-continuous        找到解后退出（默认持续轮询）\n"
              << "  --list-devices         列出所有可用设备\n"
              << "  --by-segment           使用分段模式\n"
              << "  --precompute           使用预计算模式\n"
              << "  --help, -h             显示此帮助信息\n"
              << "\n示例:\n"
              << "  " << program_name << " --visitor-id abc123 --token xyz789\n"
              << "  " << program_name << " --list-devices\n"
              << "  " << program_name << " --visitor-id abc123 --batch 256 --poll 60\n"
              << std::endl;
}

// 解析命令行参数
CommandLineArgs parseCommandLine(int argc, char** argv) {
    CommandLineArgs args;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "--visitor-id" && i + 1 < argc) {
            args.visitor_id = argv[++i];
        } else if (arg == "--token" && i + 1 < argc) {
            args.auth_token = argv[++i];
        } else if (arg == "--api-url" && i + 1 < argc) {
            args.api_url = argv[++i];
        } else if (arg == "--batch" && i + 1 < argc) {
            args.batch_size = std::stoul(argv[++i]);
        } else if (arg == "--device" && i + 1 < argc) {
            args.device_id = std::stoul(argv[++i]);
        } else if (arg == "--start" && i + 1 < argc) {
            args.start_nonce = std::stoull(argv[++i]);
        } else if (arg == "--poll" && i + 1 < argc) {
            args.poll_interval = std::stoul(argv[++i]);
        } else if (arg == "--no-continuous") {
            args.continuous = false;
        } else if (arg == "--list-devices") {
            args.list_devices = true;
        } else if (arg == "--by-segment") {
            args.by_segment = true;
        } else if (arg == "--precompute") {
            args.precompute = true;
        } else if (arg == "--help" || arg == "-h") {
            printHelp(argv[0]);
            exit(0);
        }
    }
    
    return args;
}

int main(int argc, char** argv) {
    std::cout << "========================================" << std::endl;
    std::cout << "   Argon2d PoW GPU Miner" << std::endl;
    std::cout << "   高性能CUDA挖矿程序 v1.0" << std::endl;
    std::cout << "========================================" << std::endl;
    
    // 解析命令行参数
    CommandLineArgs args = parseCommandLine(argc, argv);
    
    // 列出设备
    if (args.list_devices) {
        Argon2GPUMiner::listDevices();
        return 0;
    }
    
    // 检查必需参数
    if (args.visitor_id.empty()) {
        std::cerr << "[错误] 缺少 --visitor-id 参数" << std::endl;
        printHelp(argv[0]);
        return 1;
    }
    
    // 注册信号处理
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    
    // 初始化GPU矿工
    Argon2GPUMiner miner(args.device_id);
    g_miner = &miner;
    
    if (!miner.initialize()) {
        std::cerr << "[错误] GPU初始化失败" << std::endl;
        return 1;
    }
    
    // 配置挖矿参数
    MiningConfig config;
    config.batch_size = args.batch_size;
    config.device_id = args.device_id;
    config.start_nonce = args.start_nonce;
    config.by_segment = args.by_segment;
    config.precompute = args.precompute;
    config.poll_interval_seconds = args.poll_interval;
    config.continuous_mode = args.continuous;
    
    std::cout << "\n⚙️  挖矿配置:" << std::endl;
    std::cout << "   GPU设备: " << args.device_id << std::endl;
    std::cout << "   批处理大小: " << config.batch_size << std::endl;
    std::cout << "   起始nonce: " << config.start_nonce << std::endl;
    std::cout << "   API轮询间隔: " << config.poll_interval_seconds << " 秒" << std::endl;
    std::cout << "   连续模式: " << (config.continuous_mode ? "是" : "否") << std::endl;
    std::cout << "   分段模式: " << (config.by_segment ? "是" : "否") << std::endl;
    std::cout << "   预计算模式: " << (config.precompute ? "是" : "否") << std::endl;
    
    // 创建API客户端
    PuzzleAPIClient api_client(args.api_url);
    
    // 连接WebSocket获取sessionToken
    if (!args.auth_token.empty()) {
        api_client.connectWebSocket(args.auth_token);
    }
    
    // 设置进度回调（实时更新显示）
    std::string current_seed = "";
    uint32_t current_difficulty = 0;
    
    miner.setProgressCallback([&](const MiningStats& stats) {
        printRealtimeStats(stats, current_seed, current_difficulty);
    });
    
    std::cout << "\n" << std::string(50, '=') << std::endl;
    std::cout << "⛏️  开始挖矿..." << std::endl;
    std::cout << std::string(50, '=') << std::endl;
    
    // 挖矿循环
    while (g_running) {
        // 获取最新题目 - 使用 session_token
        auto puzzle = api_client.fetchPuzzle(args.visitor_id, api_client.getSessionToken());
        
        if (!puzzle.valid) {
            std::cerr << "[错误] 无法获取题目，5秒后重试..." << std::endl;
#ifdef _WIN32
            Sleep(5000);
#else
            sleep(5);
#endif
            continue;
        }
        
        // 检查seed是否变化
        if (puzzle.seed != current_seed) {
            if (!current_seed.empty()) {
                std::cout << "\n[轮询] Seed已更新，切换到新题目" << std::endl;
            }
            current_seed = puzzle.seed;
            current_difficulty = puzzle.difficulty;
            
            std::cout << "\n📋 新题目:" << std::endl;
            std::cout << "   Seed: " << puzzle.seed << std::endl;
            std::cout << "   难度: " << puzzle.difficulty << " bits" << std::endl;
            std::cout << "   内存: " << (puzzle.memory_cost / 1024) << " MB" << std::endl;
            std::cout << "   时间成本: " << puzzle.time_cost << std::endl;
            std::cout << "   并行度: " << puzzle.parallelism << std::endl;
            std::cout << "   平均解题时间: " << puzzle.average_solve_time << " s" << std::endl;
        }
        
        // 执行挖矿
        MiningResult result = miner.mine(
            puzzle.seed,
            args.visitor_id,
            "127.0.0.1",  // IP地址
            puzzle.difficulty,
            puzzle.memory_cost,
            puzzle.time_cost,
            puzzle.parallelism,
            config
        );
        
        if (result.found) {
            // 禁用实时显示，避免覆盖解
            miner.setProgressCallback(nullptr);
            
            // 输出到屏幕
            std::cout << "\n\n" << std::endl;
            std::cout << "╔══════════════════════════════════════════════════════════════════════════╗" << std::endl;
            std::cout << "║   🎉🎉🎉 找到解! 🎉🎉🎉                                                  ║" << std::endl;
            std::cout << "╠══════════════════════════════════════════════════════════════════════════╣" << std::endl;
            std::cout << "║   Seed:       " << std::left << std::setw(58) << result.seed << "║" << std::endl;
            std::cout << "║   Nonce:      " << std::setw(58) << result.nonce << "║" << std::endl;
            std::cout << "║   Hash:       " << std::setw(58) << result.hash_hex << "║" << std::endl;
            std::cout << "║   前导零:     " << std::setw(58) << std::to_string(result.leading_zeros) + " bits" << "║" << std::endl;
            std::cout << "║   用时:       " << std::setw(58) << std::to_string(result.elapsed_seconds) + " 秒" << "║" << std::endl;
            std::cout << "║   总哈希数:   " << std::setw(58) << result.hash_count << "║" << std::endl;
            std::cout << "║   平均速率:   " << std::setw(58) << utils::formatHashRate(result.hash_rate) << "║" << std::endl;
            std::cout << "╚══════════════════════════════════════════════════════════════════════════╝" << std::endl;
            
            // 提交解到API - 使用 session_token
            std::cout << "\n📡 正在提交解到API..." << std::endl;
            SubmitResponse submit_result = api_client.submitSolution(
                args.visitor_id,
                api_client.getSessionToken(),
                result.seed,
                result.nonce,
                result.hash_hex
            );
            
            // 追加保存到文件
            std::ofstream outFile("solutions.txt", std::ios::app);
            if (outFile.is_open()) {
                auto now = std::chrono::system_clock::now();
                auto time_t_now = std::chrono::system_clock::to_time_t(now);
                
                outFile << "═══════════════════════════════════════════════════════════════" << std::endl;
                outFile << "找到解! - " << time_t_now << std::endl;
                outFile << "═══════════════════════════════════════════════════════════════" << std::endl;
                outFile << "Seed: " << result.seed << std::endl;
                outFile << "Nonce: " << result.nonce << std::endl;
                outFile << "Hash: " << result.hash_hex << std::endl;
                outFile << "前导零: " << result.leading_zeros << " bits" << std::endl;
                outFile << "用时: " << result.elapsed_seconds << " 秒" << std::endl;
                outFile << "总哈希数: " << result.hash_count << std::endl;
                outFile << "平均速率: " << utils::formatHashRate(result.hash_rate) << std::endl;
                outFile << "═══════════════════════════════════════════════════════════════" << std::endl;
                outFile << "API提交:" << std::endl;
                outFile << "  visitorId: " << args.visitor_id << std::endl;
                outFile << "  nonce: " << result.nonce << std::endl;
                outFile << "  hash: " << result.hash_hex << std::endl;
                outFile << "═══════════════════════════════════════════════════════════════" << std::endl;
                outFile << "提交结果:" << std::endl;
                outFile << "  成功: " << (submit_result.success ? "是" : "否") << std::endl;
                outFile << "  消息: " << submit_result.message << std::endl;
                if (!submit_result.invite_code.empty()) {
                    outFile << "  邀请码: " << submit_result.invite_code << std::endl;
                }
                if (!submit_result.affiliate_url.empty()) {
                    outFile << "  Aff链接: " << submit_result.affiliate_url << std::endl;
                }
                outFile << "═══════════════════════════════════════════════════════════════" << std::endl;
                outFile << std::endl;
                outFile.close();
                std::cout << "\n💾 解已追加保存到 solutions.txt" << std::endl;
            }
            
            // 显示提交结果
            if (submit_result.success) {
                std::cout << "\n✅ 提交成功!" << std::endl;
                if (!submit_result.invite_code.empty()) {
                    std::cout << "🎁 邀请码: " << submit_result.invite_code << std::endl;
                }
                if (!submit_result.affiliate_url.empty()) {
                    std::cout << "🔗 Aff链接: " << submit_result.affiliate_url << std::endl;
                }
            } else {
                std::cout << "\n❌ 提交失败: " << submit_result.message << std::endl;
            }
            
            if (!config.continuous_mode) {
                break;
            }
            
            std::cout << "\n[轮询] 等待新题目..." << std::endl;
        } else if (!g_running) {
            std::cout << "\n\n⏹️ 挖矿已停止" << std::endl;
            break;
        }
        
        // 轮询间隔
        if (g_running) {
#ifdef _WIN32
            Sleep(config.poll_interval_seconds * 1000);
#else
            sleep(config.poll_interval_seconds);
#endif
        }
    }
    
    std::cout << "\n程序已退出" << std::endl;
    return 0;
}
