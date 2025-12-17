#pragma once

#include <string>
#include <cstdint>

namespace ipc {
namespace fdbus {

/**
 * @brief 服务端配置类
 * 
 * 配置加载优先级：
 * 1. YAML 配置文件（../../config.yaml）
 * 2. constexpr 默认值（编译时常量）
 */
class ServerConfig {
public:
    // ==================== 默认配置（constexpr 兜底）====================
    static constexpr const char* DEFAULT_CONFIG_PATH = "/home/linux/dbus_exercise_huduo/config.yaml";
    static constexpr const char* DEFAULT_SERVICE_NAME = "TestService";
    static constexpr const char* DEFAULT_LOG_PATH = "/home/linux/dbus_exercise_huduo/log/server";
    static constexpr int DEFAULT_LOG_MAX_SIZE_MB = 10;
    static constexpr int DEFAULT_LOG_MAX_FILES = 5;
    static constexpr int DEFAULT_WORKER_THREADS = 4;
    static constexpr int DEFAULT_CONNECTION_TIMEOUT_MS = 3000;
    static constexpr int DEFAULT_RETRY_COUNT = 3;

    // ==================== 配置数据结构 ====================
    struct LogConfig {
        std::string path;
        int max_size_mb;
        int max_files;
    };

    struct CommonConfig {
        std::string service_name;
        int connection_timeout_ms;
        int retry_count;
    };

    struct ServerConfigData {
        LogConfig log;
        int worker_threads;
    };
    
    struct SharedMemoryConfig {
        std::string name;
        size_t chunk_size;
        size_t batch_size;  // 每批传输的块数
    };
    
    struct FileTransferServerConfig {
        std::string save_dir;
        std::string journal_file;
    };
    
    struct FileTransferConfig {
        SharedMemoryConfig shared_memory;
        FileTransferServerConfig server;
    };

public:
    /**
     * @brief 获取配置单例
     */
    static ServerConfig& GetInstance();

    /**
     * @brief 加载配置文件
     * @param config_path 配置文件路径（可选，默认使用多级查找）
     * @return 是否成功加载配置文件
     */
    bool Load(const char* config_path = nullptr);

    /**
     * @brief 获取公共配置
     */
    const CommonConfig& GetCommonConfig() const { return m_common; }

    /**
     * @brief 获取服务端配置
     */
    const ServerConfigData& GetServerConfig() const { return m_server; }
    
    /**
     * @brief 获取文件传输配置
     */
    const FileTransferConfig& GetFileTransferConfig() const { return m_file_transfer; }

private:
    ServerConfig();  // 单例模式：私有构造
    ~ServerConfig() = default;
    ServerConfig(const ServerConfig&) = delete;
    ServerConfig& operator=(const ServerConfig&) = delete;

    /**
     * @brief 从 YAML 文件加载配置
     * @param config_path 配置文件路径
     * @return 是否成功
     */
    bool LoadFromYaml(const std::string& config_path);

    /**
     * @brief 使用默认配置
     */
    void LoadDefaults();

    /**
     * @brief 多级查找配置文件
     * @return 找到的配置文件路径，如果未找到返回空字符串
     */
    std::string FindConfigFile() const;

private:
    CommonConfig m_common;
    ServerConfigData m_server;
    FileTransferConfig m_file_transfer;
    bool m_loaded_from_file;  // 是否从文件加载成功
};

}  // namespace fdbus
}  // namespace ipc
