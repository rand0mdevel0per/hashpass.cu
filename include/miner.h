#pragma once

/**
 * Argon2d PoW GPU Miner with Real-time Stats and Polling
 * 高性能CUDA挖矿程序 - 支持实时哈希率和轮询
 */

#include <string>
#include <cstdint>
#include <vector>
#include <memory>
#include <atomic>
#include <functional>
#include <thread>
#include <mutex>
#include <chrono>

// 挖矿结果结构
struct MiningResult {
    bool found = false;
    uint64_t nonce = 0;
    std::string hash_hex;
    uint32_t leading_zeros = 0;
    double elapsed_seconds = 0.0;
    uint64_t hash_count = 0;
    double hash_rate = 0.0;
    std::string seed;  // 使用的seed
};

// 挖矿配置
struct MiningConfig {
    uint64_t start_nonce = 0;
    uint64_t end_nonce = UINT64_MAX;
    uint32_t batch_size = 128;
    uint32_t device_id = 0;
    bool by_segment = false;
    bool precompute = false;
    uint32_t poll_interval_seconds = 30;  // 轮询API间隔
    bool continuous_mode = true;  // 是否持续轮询模式
};

// API响应结构
struct PuzzleResponse {
    std::string seed;
    uint32_t difficulty = 0;
    uint32_t memory_cost = 262144;  // KB
    uint32_t time_cost = 1;
    uint32_t parallelism = 1;
    uint32_t worker_count = 4;
    double puzzle_start_time = 0.0;
    double last_solve_time = 0.0;
    double average_solve_time = 0.0;
    
    bool valid = false;
};

// 提交解响应结构
struct SubmitResponse {
    bool success = false;
    std::string message;
    std::string invite_code;  // 邀请码
    std::string affiliate_url;  // aff链接
};

// 实时统计信息
struct MiningStats {
    uint64_t total_hashes = 0;
    double current_hash_rate = 0.0;
    double avg_hash_rate = 0.0;
    uint64_t current_nonce = 0;
    std::string best_hash;
    uint32_t best_leading_zeros = 0;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point last_update;
};

// API客户端类
class PuzzleAPIClient {
public:
    explicit PuzzleAPIClient(const std::string& base_url = "https://pow.147269358.xyz");
    ~PuzzleAPIClient();
    
    // 连接WebSocket获取sessionToken
    bool connectWebSocket(const std::string& turnstile_token);
    
    // 获取当前sessionToken
    std::string getSessionToken() const { return session_token_; }
    
    // 获取traceData
    std::string getTraceData() const { return trace_data_; }
    
    // 通知服务器开始挖矿
    bool notifyMiningStart();
    
    // 通知服务器停止挖矿
    bool notifyMiningStop();
    
    // 汇报算力
    bool reportHashrate(double hash_rate);
    
    PuzzleResponse fetchPuzzle(
        const std::string& visitor_id,
        const std::string& session_token
    );
    
    // 提交解并获取邀请码
    SubmitResponse submitSolution(
        const std::string& visitor_id,
        const std::string& session_token,
        const std::string& seed,
        uint64_t nonce,
        const std::string& hash
    );
    
private:
    std::string base_url_;
    void* curl_handle_;
    std::string session_token_;
    std::string trace_data_;
    
    // 获取Cloudflare trace
    std::string fetchTraceData();
};

// GPU矿工类
class Argon2GPUMiner {
public:
    explicit Argon2GPUMiner(uint32_t device_id = 0);
    ~Argon2GPUMiner();
    
    // 初始化
    bool initialize();
    
    // 列出所有设备
    static void listDevices();
    
    // 挖矿主函数 - 带轮询
    MiningResult mineWithPolling(
        PuzzleAPIClient& api_client,
        const std::string& visitor_id,
        const std::string& auth_token,
        const std::string& ip,
        const MiningConfig& config
    );
    
    // 单次挖矿（不轮询）
    MiningResult mine(
        const std::string& seed,
        const std::string& visitor_id,
        const std::string& ip,
        uint32_t difficulty,
        uint32_t memory_cost,      // KB
        uint32_t time_cost,
        uint32_t parallelism,
        const MiningConfig& config
    );
    
    // 停止挖矿
    void stop() { should_stop_ = true; }
    
    // 获取当前统计
    MiningStats getStats() const;
    
    // 设置进度回调
    void setProgressCallback(std::function<void(const MiningStats&)> callback) {
        progress_callback_ = callback;
    }
    
private:
    uint32_t device_id_;
    std::atomic<bool> should_stop_;
    std::function<void(const MiningStats&)> progress_callback_;
    
    mutable std::mutex stats_mutex_;
    MiningStats stats_;
    
    // 计算前导零位数
    static uint32_t countLeadingZeroBits(const uint8_t* hash);
    
    // 更新统计
    void updateStats(uint64_t nonce, uint64_t batch_size);
};

// 工具函数
namespace utils {
    // 将nonce转换为password字符串
    std::string nonceToPassword(uint64_t nonce);
    
    // 字节数组转十六进制字符串
    std::string bytesToHex(const uint8_t* data, size_t len);
    
    // 比较两个字节数组（字典序）
    int compareBytes(const uint8_t* a, const uint8_t* b, size_t len);
    
    // 清屏
    void clearScreen();
    
    // 格式化哈希率
    std::string formatHashRate(double hash_rate);
}

// 命令行参数
struct CommandLineArgs {
    std::string visitor_id;
    std::string auth_token;
    std::string api_url = "https://pow.147269358.xyz";
    uint32_t batch_size = 128;
    uint32_t device_id = 0;
    uint64_t start_nonce = 0;
    uint64_t end_nonce = UINT64_MAX;
    bool list_devices = false;
    bool by_segment = false;
    bool precompute = false;
    uint32_t poll_interval = 30;
    bool continuous = true;
};

// 解析命令行参数
CommandLineArgs parseCommandLine(int argc, char** argv);

// 打印实时统计
void printRealtimeStats(const MiningStats& stats, const std::string& seed, uint32_t difficulty);
