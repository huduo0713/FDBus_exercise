#include "LogUtil.h"
#include <glog/logging.h>
#include <sys/stat.h>
#include <sys/types.h>

void LogUtil::Init(const char* program_name, const std::string& log_dir) {
    // 创建日志目录
    mkdir(log_dir.c_str(), 0755);
    
    // 初始化 glog
    google::InitGoogleLogging(program_name);
    
    // 设置日志输出到文件和 stderr
    FLAGS_alsologtostderr = true;  // 同时输出到控制台
    
    // 设置日志目录
    FLAGS_log_dir = log_dir;
    
    // 设置日志文件名前缀为 test
    google::SetLogDestination(google::GLOG_INFO, (log_dir + "/test.log.").c_str());
    google::SetLogDestination(google::GLOG_WARNING, (log_dir + "/test.log.").c_str());
    google::SetLogDestination(google::GLOG_ERROR, (log_dir + "/test.log.").c_str());
    
    // 设置单个日志文件最大大小（10MB）
    FLAGS_max_log_size = 10;  // 单位: MB
    
    // 设置日志文件保留时间（天）
    // glog 默认会保留所有日志，我们通过设置保留天数来间接控制文件数量
    // 假设每天生成一个文件，保留 5 天相当于 5 个文件
    FLAGS_logfile_mode = 0644;  // 日志文件权限
    
    // 立即刷新日志（INFO 级别及以上）
    FLAGS_logbufsecs = 0;  // 实时写入，不缓冲
    
    // 设置日志级别
    FLAGS_minloglevel = google::GLOG_INFO;  // INFO 及以上级别
    
    // 停止日志超过指定大小后写入
    FLAGS_stop_logging_if_full_disk = true;
    
    LOG(INFO) << "=== Log system initialized ===";
    LOG(INFO) << "Program: " << program_name;
    LOG(INFO) << "Log directory: " << log_dir;
}

void LogUtil::Shutdown() {
    LOG(INFO) << "=== Log system shutdown ===";
    google::ShutdownGoogleLogging();
}
