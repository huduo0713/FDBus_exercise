#ifndef LOG_UTIL_H
#define LOG_UTIL_H

#include <string>

/**
 * @brief 日志工具类
 * 封装 glog 的初始化和配置
 */
class LogUtil {
public:
    /**
     * @brief 初始化日志系统
     * @param program_name 程序名称（用于日志文件前缀）
     * @param log_dir 日志存储目录（默认为 ./log）
     */
    static void Init(const char* program_name, const std::string& log_dir = "./log");
    
    /**
     * @brief 关闭日志系统
     */
    static void Shutdown();
    
private:
    /**
     * @brief 清理旧日志文件
     * @param log_dir 日志目录
     * @param prefix 日志文件前缀
     * @param max_files 最多保留的文件数量
     */
    static void CleanOldLogs(const std::string& log_dir, const std::string& prefix, int max_files);
    
    LogUtil() = delete;
    ~LogUtil() = delete;
};

#endif // LOG_UTIL_H
