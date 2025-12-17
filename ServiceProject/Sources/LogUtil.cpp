#include "LogUtil.h"
#include <glog/logging.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <algorithm>
#include <vector>
#include <cstring>

void LogUtil::Init(const char* program_name, const std::string& log_dir) {
    // 递归创建日志目录（支持多级目录）
    std::string parent_dir = log_dir.substr(0, log_dir.find_last_of('/'));
    if (!parent_dir.empty() && parent_dir != ".") {
        mkdir(parent_dir.c_str(), 0755);  // 创建父目录 ../log
    }
    mkdir(log_dir.c_str(), 0755);  // 创建子目录 ../log/client 或 ../log/server
    
    // 初始化 glog
    google::InitGoogleLogging(program_name);
    
    // 设置日志输出到文件（不输出到 stderr，避免重复）
    FLAGS_alsologtostderr = false;  // 仅输出到文件
    FLAGS_logtostderr = false;       // 不输出到 stderr
    FLAGS_stderrthreshold = google::GLOG_FATAL;  // 只有 FATAL 级别才输出到 stderr
    
    // 设置日志目录
    FLAGS_log_dir = log_dir;
    
    // 设置日志文件名前缀（使用 program_name）
    std::string log_prefix = log_dir + "/" + program_name;
    google::SetLogDestination(google::GLOG_INFO, (log_prefix + ".log.").c_str());
    google::SetLogDestination(google::GLOG_WARNING, "");  // 不单独创建 WARNING 文件
    google::SetLogDestination(google::GLOG_ERROR, "");    // 不单独创建 ERROR 文件
    
    // 设置单个日志文件最大大小（10MB）
    FLAGS_max_log_size = 10;  // 单位: MB
    
    // 设置日志文件权限
    FLAGS_logfile_mode = 0644;
    
    // 立即刷新日志（INFO 级别及以上）
    FLAGS_logbufsecs = 0;  // 实时写入，不缓冲
    
    // 设置日志级别
    FLAGS_minloglevel = google::GLOG_INFO;  // INFO 及以上级别
    
    // 停止日志超过指定大小后写入
    FLAGS_stop_logging_if_full_disk = true;
    
    LOG(INFO) << "=== Log system initialized ===";
    LOG(INFO) << "Program: " << program_name;
    LOG(INFO) << "Log directory: " << log_dir;
    
    // 在初始化完成后清理旧日志（此时新日志文件已创建）
    // 保留最新的 5 个文件（包括刚创建的）
    CleanOldLogs(log_dir, std::string(program_name) + ".log.", 5);
}

void LogUtil::Shutdown() {
    LOG(INFO) << "=== Log system shutdown ===";
    google::ShutdownGoogleLogging();
}

void LogUtil::CleanOldLogs(const std::string& log_dir, const std::string& prefix, int max_files) {
    DIR* dir = opendir(log_dir.c_str());
    if (!dir) {
        return;
    }
    
    // 收集所有匹配的日志文件
    std::vector<std::pair<std::string, time_t>> log_files;
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string filename = entry->d_name;
        
        // 跳过软链接（如 server.INFO）
        if (filename.find(prefix) == 0 && filename.find(".log.") != std::string::npos) {
            std::string full_path = log_dir + "/" + filename;
            struct stat file_stat;
            if (stat(full_path.c_str(), &file_stat) == 0 && S_ISREG(file_stat.st_mode)) {
                log_files.push_back({full_path, file_stat.st_mtime});
            }
        }
    }
    closedir(dir);
    
    // 如果文件数量超过限制，删除最旧的
    if (log_files.size() > static_cast<size_t>(max_files)) {
        // 按修改时间排序（从旧到新）
        std::sort(log_files.begin(), log_files.end(),
                  [](const auto& a, const auto& b) { return a.second < b.second; });
        
        // 删除最旧的文件
        size_t files_to_delete = log_files.size() - max_files;
        for (size_t i = 0; i < files_to_delete; ++i) {
            remove(log_files[i].first.c_str());
        }
    }
}
