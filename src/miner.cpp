#include "miner.h"
#include <iostream>
#include <chrono>
#include <cstring>
#include <curl/curl.h>
#include <json/json.h>
#include <iomanip>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

// 必须在使用 argon2-cuda 头文件前定义 HAVE_CUDA
#ifndef HAVE_CUDA
#define HAVE_CUDA 1
#endif

// argon2-gpu headers
#include "argon2-cuda/globalcontext.h"
#include "argon2-cuda/programcontext.h"
#include "argon2-cuda/processingunit.h"
#include "argon2-cuda/device.h"
#include "argon2-gpu-common/argon2params.h"
#include "argon2.h"

using namespace argon2;

// 静态回调函数用于接收HTTP响应
static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

// API客户端实现
PuzzleAPIClient::PuzzleAPIClient(const std::string& base_url) 
    : base_url_(base_url), curl_handle_(nullptr) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

PuzzleAPIClient::~PuzzleAPIClient() {
    curl_global_cleanup();
}

// 获取Cloudflare trace数据
std::string PuzzleAPIClient::fetchTraceData() {
    std::string result;
    
    CURL* curl = curl_easy_init();
    if (!curl) return result;
    
    std::string readBuffer;
    std::string url = base_url_ + "/cdn-cgi/trace";
    
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    
    CURLcode res = curl_easy_perform(curl);
    
    if (res == CURLE_OK) {
        long http_code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
        if (http_code == 200) {
            trace_data_ = readBuffer;
            result = readBuffer;
        }
    }
    
    curl_easy_cleanup(curl);
    return result;
}

// 连接WebSocket获取sessionToken
bool PuzzleAPIClient::connectWebSocket(const std::string& turnstile_token) {
    std::cout << "[WebSocket] 正在连接..." << std::endl;
    
    CURL* curl = curl_easy_init();
    if (!curl) {
        std::cerr << "[WebSocket] CURL初始化失败" << std::endl;
        return false;
    }
    
    // 先获取traceData
    fetchTraceData();
    
    // 构建WebSocket URL
    std::string ws_url = base_url_ + "/api/ws?token=" + turnstile_token;
    
    // 使用HTTP GET建立WebSocket连接
    // curl的WebSocket支持需要用 CURLOPT_CONNECT_ONLY 或自定义处理
    // 这里我们用简单的方式：通过HTTP Upgrade
    
    std::string readBuffer;
    
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Upgrade: websocket");
    headers = curl_slist_append(headers, "Connection: Upgrade");
    headers = curl_slist_append(headers, "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==");
    headers = curl_slist_append(headers, "Sec-WebSocket-Version: 13");
    
    curl_easy_setopt(curl, CURLOPT_URL, ws_url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(curl, CURLOPT_HEADER, 1L);
    
    CURLcode res = curl_easy_perform(curl);
    
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
    
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    
    // WebSocket连接需要101 Switching Protocols
    // 如果返回200/404说明token可能无效
    if (http_code == 101) {
        // 从响应头中提取sessionToken (如果有)
        // 但更好的方式是用专门的WebSocket库
        // 这里我们假设直接用turnstile token作为session token
        session_token_ = turnstile_token;
        std::cout << "[WebSocket] 连接成功 (HTTP " << http_code << ")" << std::endl;
        return true;
    }
    
    // 如果WebSocket升级失败，尝试直接用token作为session token
    std::cout << "[WebSocket] 连接返回 " << http_code << "，使用token作为session token" << std::endl;
    session_token_ = turnstile_token;
    return !turnstile_token.empty();
}

PuzzleResponse PuzzleAPIClient::fetchPuzzle(
    const std::string& visitor_id,
    const std::string& session_token
) {
    PuzzleResponse response;
    response.valid = false;
    
    CURL* curl = curl_easy_init();
    if (!curl) {
        std::cerr << "[错误] 无法初始化CURL" << std::endl;
        return response;
    }
    
    std::string readBuffer;
    std::string url = base_url_ + "/api/puzzle";
    
    // 准备POST数据
    Json::Value postData;
    postData["visitorId"] = visitor_id;
    
    Json::StreamWriterBuilder writer;
    std::string postStr = Json::writeString(writer, postData);
    
    // 设置headers - 模拟浏览器环境
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, "Accept: application/json, text/plain, */*");
    headers = curl_slist_append(headers, "Accept-Language: zh-CN,zh;q=0.9,en;q=0.8");
    headers = curl_slist_append(headers, "User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/134.0.0.0 Safari/537.36");
    headers = curl_slist_append(headers, "Origin: https://pow.147269358.xyz");
    headers = curl_slist_append(headers, "Referer: https://pow.147269358.xyz/");
    
    if (!session_token.empty()) {
        headers = curl_slist_append(headers, 
            ("Authorization: Bearer " + session_token).c_str());
    }
    
    // 设置CURL选项
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postStr.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    
    // 执行请求
    CURLcode res = curl_easy_perform(curl);
    
    if (res == CURLE_OK) {
        long http_code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
        
        if (http_code == 200) {
            Json::Reader reader;
            Json::Value root;
            
            if (reader.parse(readBuffer, root)) {
                response.seed = root.get("seed", "").asString();
                response.difficulty = root.get("difficulty", 0).asUInt();
                response.memory_cost = root.get("memory_cost", 262144).asUInt();
                response.time_cost = root.get("time_cost", 1).asUInt();
                response.parallelism = root.get("parallelism", 1).asUInt();
                response.worker_count = root.get("worker_count", 4).asUInt();
                response.puzzle_start_time = root.get("puzzle_start_time", 0.0).asDouble();
                response.last_solve_time = root.get("last_solve_time", 0.0).asDouble();
                response.average_solve_time = root.get("average_solve_time", 0.0).asDouble();
                response.valid = true;
            }
        } else {
            std::cerr << "[fetchPuzzle] HTTP " << http_code << ": " << readBuffer << std::endl;
        }
    }
    
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    
    return response;
}

// 提交解到API并获取邀请码
// 使用 /api/verify 端点，根据 mining.js 的实现
SubmitResponse PuzzleAPIClient::submitSolution(
    const std::string& visitor_id,
    const std::string& session_token,
    const std::string& seed,
    uint64_t nonce,
    const std::string& hash
) {
    SubmitResponse response;
    
    CURL* curl = curl_easy_init();
    if (!curl) {
        response.message = "无法初始化CURL";
        return response;
    }
    
    // 确保有traceData
    if (trace_data_.empty()) {
        fetchTraceData();
    }
    
    std::string readBuffer;
    std::string url = base_url_ + "/api/verify";
    
    // 准备POST数据 - 按照 mining.js 的格式
    Json::Value postData;
    postData["visitorId"] = visitor_id;
    postData["nonce"] = Json::Value::UInt64(nonce);
    postData["submittedSeed"] = seed;
    postData["traceData"] = trace_data_;
    postData["hash"] = hash;
    
    Json::StreamWriterBuilder writer;
    std::string postStr = Json::writeString(writer, postData);
    
    std::cout << "[提交] 发送数据: " << postStr << std::endl;
    
    // 设置headers - 模拟浏览器环境
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, "Accept: application/json, text/plain, */*");
    headers = curl_slist_append(headers, "Accept-Language: zh-CN,zh;q=0.9,en;q=0.8");
    headers = curl_slist_append(headers, "User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/134.0.0.0 Safari/537.36");
    headers = curl_slist_append(headers, "Origin: https://pow.147269358.xyz");
    headers = curl_slist_append(headers, "Referer: https://pow.147269358.xyz/");
    
    if (!session_token.empty()) {
        headers = curl_slist_append(headers, 
            ("Authorization: Bearer " + session_token).c_str());
    }
    
    // 设置CURL选项
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postStr.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    
    // 执行请求
    CURLcode res = curl_easy_perform(curl);
    
    if (res == CURLE_OK) {
        long http_code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
        
        if (http_code == 200) {
            Json::Reader reader;
            Json::Value root;
            
            if (reader.parse(readBuffer, root)) {
                response.success = root.get("success", false).asBool();
                response.message = root.get("message", "").asString();
                
                // 尝试获取邀请码或aff链接
                if (root.isMember("invite_code")) {
                    response.invite_code = root["invite_code"].asString();
                }
                if (root.isMember("affiliate_url")) {
                    response.affiliate_url = root["affiliate_url"].asString();
                }
                if (root.isMember("aff")) {
                    response.affiliate_url = root["aff"].asString();
                }
                if (root.isMember("code")) {
                    response.invite_code = root["code"].asString();
                }
                if (root.isMember("detail")) {
                    response.message = root["detail"].asString();
                }
            } else {
                response.message = "JSON解析失败: " + readBuffer;
            }
        } else {
            response.message = "HTTP " + std::to_string(http_code) + ": " + readBuffer;
        }
    } else {
        response.message = std::string("CURL错误: ") + curl_easy_strerror(res);
    }
    
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    
    return response;
}

// 通知服务器开始挖矿
bool PuzzleAPIClient::notifyMiningStart() {
    if (session_token_.empty()) {
        std::cerr << "[警告] session_token 为空，无法通知服务器开始挖矿" << std::endl;
        return false;
    }
    
    std::cout << "[算力] 通知服务器开始挖矿..." << std::endl;
    
    CURL* curl = curl_easy_init();
    if (!curl) return false;
    
    std::string readBuffer;
    std::string url = base_url_ + "/api/ws";
    
    // 模拟 WebSocket 消息：mining_start
    // 由于curl的WebSocket支持有限，这里用HTTP POST模拟
    Json::Value postData;
    postData["type"] = "mining_start";
    
    Json::StreamWriterBuilder writer;
    std::string postStr = Json::writeString(writer, postData);
    
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, 
        ("Authorization: Bearer " + session_token_).c_str());
    
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postStr.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    
    curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    
    return true;
}

// 通知服务器停止挖矿
bool PuzzleAPIClient::notifyMiningStop() {
    if (session_token_.empty()) {
        return false;
    }
    
    std::cout << "[算力] 通知服务器停止挖矿..." << std::endl;
    
    CURL* curl = curl_easy_init();
    if (!curl) return false;
    
    std::string readBuffer;
    std::string url = base_url_ + "/api/ws";
    
    Json::Value postData;
    postData["type"] = "mining_stop";
    
    Json::StreamWriterBuilder writer;
    std::string postStr = Json::writeString(writer, postData);
    
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, 
        ("Authorization: Bearer " + session_token_).c_str());
    
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postStr.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    
    curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    
    return true;
}

// 汇报算力
bool PuzzleAPIClient::reportHashrate(double hash_rate) {
    if (session_token_.empty()) {
        return false;
    }
    
    CURL* curl = curl_easy_init();
    if (!curl) return false;
    
    std::string readBuffer;
    std::string url = base_url_ + "/api/ws";
    
    Json::Value postData;
    postData["type"] = "hashrate";
    postData["payload"]["rate"] = hash_rate;
    postData["payload"]["timestamp"] = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count() / 1000.0;
    
    Json::StreamWriterBuilder writer;
    std::string postStr = Json::writeString(writer, postData);
    
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, 
        ("Authorization: Bearer " + session_token_).c_str());
    
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postStr.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    
    curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    
    return true;
}

// 工具函数实现
namespace utils {
    std::string nonceToPassword(uint64_t nonce) {
        return std::to_string(nonce);
    }
    
    std::string bytesToHex(const uint8_t* data, size_t len) {
        static const char hex_chars[] = "0123456789abcdef";
        std::string result;
        result.reserve(len * 2);
        
        for (size_t i = 0; i < len; i++) {
            result.push_back(hex_chars[(data[i] >> 4) & 0xF]);
            result.push_back(hex_chars[data[i] & 0xF]);
        }
        
        return result;
    }
    
    int compareBytes(const uint8_t* a, const uint8_t* b, size_t len) {
        for (size_t i = 0; i < len; i++) {
            if (a[i] < b[i]) return -1;
            if (a[i] > b[i]) return 1;
        }
        return 0;
    }
    
    void clearScreen() {
#ifdef _WIN32
        system("cls");
#else
        system("clear");
#endif
    }
    
    std::string formatHashRate(double hash_rate) {
        std::stringstream ss;
        ss << std::fixed << std::setprecision(2);
        
        if (hash_rate >= 1e9) {
            ss << (hash_rate / 1e9) << " GH/s";
        } else if (hash_rate >= 1e6) {
            ss << (hash_rate / 1e6) << " MH/s";
        } else if (hash_rate >= 1e3) {
            ss << (hash_rate / 1e3) << " KH/s";
        } else {
            ss << hash_rate << " H/s";
        }
        
        return ss.str();
    }
}

// GPU矿工实现
Argon2GPUMiner::Argon2GPUMiner(uint32_t device_id) 
    : device_id_(device_id), should_stop_(false) {
    stats_.start_time = std::chrono::steady_clock::now();
    stats_.last_update = stats_.start_time;
}

Argon2GPUMiner::~Argon2GPUMiner() = default;

bool Argon2GPUMiner::initialize() {
    try {
        std::cout << "[初始化] 正在检测CUDA设备..." << std::endl;
        cuda::GlobalContext global;
        auto& devices = global.getAllDevices();
        
        std::cout << "[初始化] 找到 " << devices.size() << " 个CUDA设备" << std::endl;
        
        if (devices.empty()) {
            std::cerr << "[错误] 没有找到CUDA设备" << std::endl;
            return false;
        }
        
        if (device_id_ >= devices.size()) {
            std::cerr << "[错误] 设备ID超出范围" << std::endl;
            return false;
        }
        
        std::cout << "[初始化] 将使用设备 #" << device_id_ << ": " << devices[device_id_].getName() << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[错误] CUDA初始化异常: " << e.what() << std::endl;
        return false;
    }
}

void Argon2GPUMiner::listDevices() {
    try {
        std::cout << "\n正在检测CUDA设备..." << std::endl;
        cuda::GlobalContext global;
        auto& devices = global.getAllDevices();
        
        std::cout << "可用的CUDA设备:" << std::endl;
        std::cout << "================" << std::endl;
        
        if (devices.empty()) {
            std::cout << "未找到CUDA设备" << std::endl;
        } else {
            for (size_t i = 0; i < devices.size(); i++) {
                auto& device = devices[i];
                std::cout << "设备 #" << i << ": " << device.getName() << std::endl;
                std::cout << "  " << device.getInfo() << std::endl;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "检测CUDA设备时出错: " << e.what() << std::endl;
    }
}

MiningStats Argon2GPUMiner::getStats() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return stats_;
}

void Argon2GPUMiner::updateStats(uint64_t nonce, uint64_t batch_size) {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    
    stats_.total_hashes += batch_size;
    stats_.current_nonce = nonce;
    
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration<double>(now - stats_.start_time).count();
    
    if (elapsed > 0) {
        stats_.avg_hash_rate = stats_.total_hashes / elapsed;
    }
    
    // 计算瞬时哈希率（最近2秒）
    auto time_since_last = std::chrono::duration<double>(now - stats_.last_update).count();
    if (time_since_last >= 2.0) {
        static uint64_t last_hashes = 0;
        stats_.current_hash_rate = (stats_.total_hashes - last_hashes) / time_since_last;
        last_hashes = stats_.total_hashes;
        stats_.last_update = now;
    }
}

uint32_t Argon2GPUMiner::countLeadingZeroBits(const uint8_t* hash) {
    uint32_t bits = 0;
    for (int i = 0; i < 32; i++) {
        uint8_t byte = hash[i];
        if (byte == 0) {
            bits += 8;
        } else {
            for (int j = 7; j >= 0; j--) {
                if ((byte >> j) & 1) {
                    return bits;
                }
                bits++;
            }
        }
    }
    return bits;
}

MiningResult Argon2GPUMiner::mine(
    const std::string& seed,
    const std::string& visitor_id,
    const std::string& ip,
    uint32_t difficulty,
    uint32_t memory_cost,
    uint32_t time_cost,
    uint32_t parallelism,
    const MiningConfig& config
) {
    MiningResult result;
    result.seed = seed;
    should_stop_ = false;
    
    try {
        // 重置统计
        {
            std::lock_guard<std::mutex> lock(stats_mutex_);
            stats_ = MiningStats();
            stats_.start_time = std::chrono::steady_clock::now();
            stats_.last_update = stats_.start_time;
        }
        
        // 准备salt
        std::string salt_str = seed + "|" + visitor_id + "|" + ip;
        
        // 根据难度计算目标hash
        uint8_t target[32];
        memset(target, 0xFF, 32);
        
        uint32_t zero_bytes = difficulty / 8;
        uint32_t remaining_bits = difficulty % 8;
        
        for (uint32_t i = 0; i < zero_bytes && i < 32; i++) {
            target[i] = 0;
        }
        
        if (zero_bytes < 32 && remaining_bits > 0) {
            target[zero_bytes] = (0xFF >> remaining_bits) << remaining_bits;
        }
        
        // 创建Argon2参数
        Argon2Params params(
            32,
            salt_str.c_str(),
            salt_str.length(),
            nullptr, 0,
            nullptr, 0,
            time_cost,
            memory_cost,
            parallelism
        );
        
        std::cout << "[挖矿] 初始化CUDA..." << std::endl;
        
        // 获取CUDA设备
        cuda::GlobalContext global;
        auto& devices = global.getAllDevices();
        
        std::cout << "[挖矿] 找到 " << devices.size() << " 个设备" << std::endl;
        
        if (devices.empty()) {
            std::cerr << "[错误] 没有可用的CUDA设备" << std::endl;
            return result;
        }
        
        if (device_id_ >= devices.size()) {
            std::cerr << "[错误] 设备ID " << device_id_ << " 超出范围 (0-" << devices.size()-1 << ")" << std::endl;
            return result;
        }
        
        auto& device = devices[device_id_];
        std::cout << "[挖矿] 使用设备: " << device.getName() << std::endl;
        
        std::cout << "[挖矿] 创建ProgramContext..." << std::endl;
        // 创建程序上下文
        cuda::ProgramContext progCtx(&global, { device }, argon2::ARGON2_D, argon2::ARGON2_VERSION_13);
        
        std::cout << "[挖矿] 创建ProcessingUnit (batch=" << config.batch_size << ", memory=" << memory_cost << "KB)..." << std::endl;
        // 创建处理单元
        cuda::ProcessingUnit pu(
            &progCtx, &params, &device, 
            config.batch_size, 
            config.by_segment, 
            config.precompute
        );
        
        std::cout << "[挖矿] ProcessingUnit创建成功，准备开始挖矿..." << std::endl;
        
        // 分配密码缓冲区
        std::vector<std::string> passwords(config.batch_size);
        auto hash_buffer = std::make_unique<uint8_t[]>(32);
        
        // 记录最佳hash
        uint8_t best_hash[32];
        memset(best_hash, 0xFF, 32);
        uint64_t best_nonce = 0;
        uint32_t best_leading_zeros = 0;
        
        uint64_t current_nonce = config.start_nonce;
        
        std::cout << "[挖矿] 开始挖矿循环，起始nonce=" << current_nonce << std::endl;
        
        while (!should_stop_ && current_nonce < config.end_nonce) {
            // 准备本批次的password
            for (size_t i = 0; i < config.batch_size; i++) {
                passwords[i] = utils::nonceToPassword(current_nonce + i);
            }
            
            // 设置password
            for (size_t i = 0; i < config.batch_size; i++) {
                pu.setPassword(i, passwords[i].c_str(), passwords[i].length());
            }
            
            // 执行计算
            pu.beginProcessing();
            pu.endProcessing();
            
            // 获取结果并检查
            for (size_t i = 0; i < config.batch_size; i++) {
                pu.getHash(i, hash_buffer.get());
                
                uint64_t nonce = current_nonce + i;
                
                // 检查是否满足难度要求
                if (utils::compareBytes(hash_buffer.get(), target, 32) < 0) {
                    auto end_time = std::chrono::steady_clock::now();
                    auto elapsed = std::chrono::duration<double>(end_time - stats_.start_time).count();
                    
                    result.found = true;
                    result.nonce = nonce;
                    result.hash_hex = utils::bytesToHex(hash_buffer.get(), 32);
                    result.leading_zeros = countLeadingZeroBits(hash_buffer.get());
                    result.elapsed_seconds = elapsed;
                    
                    {
                        std::lock_guard<std::mutex> lock(stats_mutex_);
                        result.hash_count = stats_.total_hashes + i + 1;
                        result.hash_rate = result.hash_count / elapsed;
                    }
                    
                    return result;
                }
                
                // 更新最佳hash
                uint32_t lz = countLeadingZeroBits(hash_buffer.get());
                if (lz > best_leading_zeros || 
                    (lz == best_leading_zeros && utils::compareBytes(hash_buffer.get(), best_hash, 32) < 0)) {
                    memcpy(best_hash, hash_buffer.get(), 32);
                    best_nonce = nonce;
                    best_leading_zeros = lz;
                    
                    std::lock_guard<std::mutex> lock(stats_mutex_);
                    stats_.best_hash = utils::bytesToHex(best_hash, 32);
                    stats_.best_leading_zeros = best_leading_zeros;
                }
            }
            
            current_nonce += config.batch_size;
            
            // 更新统计
            updateStats(current_nonce, config.batch_size);
            
            // 调用进度回调
            if (progress_callback_) {
                progress_callback_(getStats());
            }
        }
        
        // 挖矿结束
        auto end_time = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration<double>(end_time - stats_.start_time).count();
        
        result.found = false;
        result.nonce = best_nonce;
        result.hash_hex = utils::bytesToHex(best_hash, 32);
        result.leading_zeros = best_leading_zeros;
        result.elapsed_seconds = elapsed;
        
        {
            std::lock_guard<std::mutex> lock(stats_mutex_);
            result.hash_count = stats_.total_hashes;
            result.hash_rate = elapsed > 0 ? stats_.total_hashes / elapsed : 0;
        }
        
        std::cout << "[挖矿] 挖矿结束，共计算 " << result.hash_count << " 个哈希" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "[错误] CUDA运行时异常: " << e.what() << std::endl;
    }
    
    return result;
}

// 带轮询的挖矿
MiningResult Argon2GPUMiner::mineWithPolling(
    PuzzleAPIClient& api_client,
    const std::string& visitor_id,
    const std::string& auth_token,
    const std::string& ip,
    const MiningConfig& config
) {
    MiningResult final_result;
    std::string current_seed = "";
    
    while (!should_stop_) {
        // 获取最新题目
        auto puzzle = api_client.fetchPuzzle(visitor_id, auth_token);
        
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
            
            std::cout << "\n📋 新题目:" << std::endl;
            std::cout << "   Seed: " << puzzle.seed << std::endl;
            std::cout << "   难度: " << puzzle.difficulty << " bits" << std::endl;
            std::cout << "   内存: " << (puzzle.memory_cost / 1024) << " MB" << std::endl;
            std::cout << "   时间成本: " << puzzle.time_cost << std::endl;
            std::cout << "   并行度: " << puzzle.parallelism << std::endl;
            std::cout << "   平均解题时间: " << puzzle.average_solve_time << " s" << std::endl;
        }
        
        // 挖矿配置
        MiningConfig current_config = config;
        current_config.end_nonce = config.start_nonce + 1000000000ULL; // 每次挖10亿个nonce
        
        // 执行挖矿
        MiningResult result = mine(
            puzzle.seed,
            visitor_id,
            ip,
            puzzle.difficulty,
            puzzle.memory_cost,
            puzzle.time_cost,
            puzzle.parallelism,
            current_config
        );
        
        if (result.found) {
            std::cout << "\n🎉 找到解!" << std::endl;
            std::cout << "   Seed: " << result.seed << std::endl;
            std::cout << "   Nonce: " << result.nonce << std::endl;
            std::cout << "   Hash: " << result.hash_hex << std::endl;
            std::cout << "   前导零: " << result.leading_zeros << " bits" << std::endl;
            std::cout << "   用时: " << result.elapsed_seconds << " 秒" << std::endl;
            std::cout << "   平均速率: " << utils::formatHashRate(result.hash_rate) << std::endl;
            
            final_result = result;
            
            if (!config.continuous_mode) {
                return final_result;
            }
            
            // 连续模式下，继续挖下一题
            std::cout << "\n[轮询] 等待新题目..." << std::endl;
        }
        
        // 等待后再次轮询
        if (!should_stop_) {
#ifdef _WIN32
            Sleep(config.poll_interval_seconds * 1000);
#else
            sleep(config.poll_interval_seconds);
#endif
        }
    }
    
    return final_result;
}
