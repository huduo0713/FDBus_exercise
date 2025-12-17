#include "Config.h"
#include <yaml-cpp/yaml.h>
#include <glog/logging.h>
#include <fstream>
#include <iostream>
#include <unistd.h>
#include <limits.h>

namespace ipc {
namespace fdbus {

ServerConfig& ServerConfig::GetInstance() {
    static ServerConfig instance;
    return instance;
}

ServerConfig::ServerConfig() : m_loaded_from_file(false) {
    // 构造时自动加载配置（使用标准输出，避免依赖 glog）
    Load();
}

bool ServerConfig::Load(const char* config_path) {
    std::string path_to_load;
    
    // 1. 如果指定了路径，直接使用
    if (config_path != nullptr && config_path[0] != '\0') {
        path_to_load = config_path;
    } else {
        // 2. 多级查找配置文件
        path_to_load = FindConfigFile();
    }
    
    // 3. 尝试从 YAML 加载
    if (!path_to_load.empty() && LoadFromYaml(path_to_load)) {
        std::cout << "[ServerConfig] Loaded configuration from: " << path_to_load << std::endl;
        m_loaded_from_file = true;
        return true;
    }
    
    // 4. 加载失败，使用默认值
    std::cerr << "[ServerConfig] Failed to load config file, using default values" << std::endl;
    LoadDefaults();
    m_loaded_from_file = false;
    return false;
}

std::string ServerConfig::FindConfigFile() const {
    // 候选路径列表（按优先级）
    const char* candidate_paths[] = {
        DEFAULT_CONFIG_PATH,        // ../../config.yaml（从 build/ 目录）
        "./config.yaml",            // 当前目录
        "../config.yaml",           // 上级目录
        nullptr
    };
    
    // 检查环境变量
    const char* env_path = std::getenv("FDBUS_CONFIG_PATH");
    if (env_path != nullptr) {
        std::ifstream test(env_path);
        if (test.good()) {
            return env_path;
        }
    }
    
    // 依次检查候选路径
    for (int i = 0; candidate_paths[i] != nullptr; ++i) {
        std::ifstream test(candidate_paths[i]);
        if (test.good()) {
            return candidate_paths[i];
        }
    }
    
    return "";  // 未找到
}

bool ServerConfig::LoadFromYaml(const std::string& config_path) {
    try {
        YAML::Node config = YAML::LoadFile(config_path);
        
        // 解析公共配置
        if (config["common"]) {
            auto common = config["common"];
            m_common.service_name = common["service_name"].as<std::string>(DEFAULT_SERVICE_NAME);
            m_common.connection_timeout_ms = common["connection_timeout_ms"].as<int>(DEFAULT_CONNECTION_TIMEOUT_MS);
            m_common.retry_count = common["retry_count"].as<int>(DEFAULT_RETRY_COUNT);
        } else {
            // 使用默认公共配置
            m_common.service_name = DEFAULT_SERVICE_NAME;
            m_common.connection_timeout_ms = DEFAULT_CONNECTION_TIMEOUT_MS;
            m_common.retry_count = DEFAULT_RETRY_COUNT;
        }
        
        // 解析服务端配置
        if (config["server"]) {
            auto server = config["server"];
            
            // 日志配置
            if (server["log"]) {
                auto log = server["log"];
                m_server.log.path = log["path"].as<std::string>(DEFAULT_LOG_PATH);
                m_server.log.max_size_mb = log["max_size_mb"].as<int>(DEFAULT_LOG_MAX_SIZE_MB);
                m_server.log.max_files = log["max_files"].as<int>(DEFAULT_LOG_MAX_FILES);
            } else {
                m_server.log.path = DEFAULT_LOG_PATH;
                m_server.log.max_size_mb = DEFAULT_LOG_MAX_SIZE_MB;
                m_server.log.max_files = DEFAULT_LOG_MAX_FILES;
            }
            
            // 工作线程数
            m_server.worker_threads = server["worker_threads"].as<int>(DEFAULT_WORKER_THREADS);
        } else {
            // 使用默认服务端配置
            LoadDefaults();
        }
        
        // 解析文件传输配置
        if (config["file_transfer"]) {
            auto ft = config["file_transfer"];
            
            // 共享内存配置
            if (ft["shared_memory"]) {
                auto shm = ft["shared_memory"];
                m_file_transfer.shared_memory.name = shm["name"].as<std::string>("/fdbus_file_transfer");
                m_file_transfer.shared_memory.chunk_size = shm["chunk_size"].as<size_t>(1024);
                m_file_transfer.shared_memory.batch_size = shm["batch_size"].as<size_t>(1024);
            }
            
            // 服务端配置
            if (ft["server"]) {
                auto server_ft = ft["server"];
                m_file_transfer.server.save_dir = server_ft["save_dir"].as<std::string>("/tmp/fdbus_received");
                m_file_transfer.server.journal_file = server_ft["journal_file"].as<std::string>("/tmp/fdbus_received/.fdbus_transfer_journal.json");
            }
        } else {
            // 默认文件传输配置
            m_file_transfer.shared_memory.name = "/fdbus_file_transfer";
            m_file_transfer.shared_memory.chunk_size = 1024;
            m_file_transfer.shared_memory.batch_size = 1024;
            m_file_transfer.server.save_dir = "/tmp/fdbus_received";
            m_file_transfer.server.journal_file = "/tmp/fdbus_received/.fdbus_transfer_journal.json";
        }
        
        return true;
    } catch (const YAML::Exception& e) {
        std::cerr << "[ServerConfig] YAML parse error: " << e.what() << std::endl;
        return false;
    } catch (const std::exception& e) {
        std::cerr << "[ServerConfig] Error loading config: " << e.what() << std::endl;
        return false;
    }
}

void ServerConfig::LoadDefaults() {
    // 公共配置默认值
    m_common.service_name = DEFAULT_SERVICE_NAME;
    m_common.connection_timeout_ms = DEFAULT_CONNECTION_TIMEOUT_MS;
    m_common.retry_count = DEFAULT_RETRY_COUNT;
    
    // 服务端配置默认值
    m_server.log.path = DEFAULT_LOG_PATH;
    m_server.log.max_size_mb = DEFAULT_LOG_MAX_SIZE_MB;
    m_server.log.max_files = DEFAULT_LOG_MAX_FILES;
    m_server.worker_threads = DEFAULT_WORKER_THREADS;
}

}  // namespace fdbus
}  // namespace ipc
