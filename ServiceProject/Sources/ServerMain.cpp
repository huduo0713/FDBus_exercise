#include "TestServer.h"
#include "LogUtil.h"
#include "Config.h"
#include <glog/logging.h>
#include <fdbus/CBaseWorker.h>
#include <fdbus/CFdbContext.h>
#include <fdbus/common_defs.h>
#include <signal.h>
#include <unistd.h>
#include <iostream>
#include <string>

using namespace ipc::fdbus;

// 全局标志，用于优雅退出
static volatile bool g_running = true;

// 信号处理函数
void SignalHandler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        LOG(INFO) << "[ServerMain] Received signal " << signal << ", shutting down...";
        g_running = false;
    }
}

int main(int argc, char* argv[]) {
    // 加载配置（优先级：YAML > constexpr 默认值）
    auto& config = ServerConfig::GetInstance();
    const auto& common_cfg = config.GetCommonConfig();
    const auto& server_cfg = config.GetServerConfig();
    
    // 初始化日志系统（使用配置文件中的路径）
    LogUtil::Init("server", server_cfg.log.path);
    LOG(INFO) << "[ServerMain] ========== Server Starting ==========";
    LOG(INFO) << "[ServerMain] Service Name: " << common_cfg.service_name;
    LOG(INFO) << "[ServerMain] Log Path: " << server_cfg.log.path;
    LOG(INFO) << "[ServerMain] Worker Threads: " << server_cfg.worker_threads;
    
    // 注册信号处理
    signal(SIGINT, SignalHandler);
    signal(SIGTERM, SignalHandler);
    LOG(INFO) << "[ServerMain] Signal handlers registered (SIGINT, SIGTERM)";
    
    // 启动 FDBus 上下文
    FDB_CONTEXT->start();
    LOG(INFO) << "[ServerMain] FDBus context started";
    
    // 创建工作线程（FDBus 需要）
    CBaseWorker worker;
    worker.start();
    LOG(INFO) << "[ServerMain] Worker thread started";
    
    // 创建并启动 TestServer（放在单独作用域内，确保在日志关闭前析构）
    const char* server_name = common_cfg.service_name.c_str();
    {
        TestServer server(server_name, &worker);
        
        // 初始化文件传输处理器（使用配置文件中的参数）
        const auto& ft_cfg = config.GetFileTransferConfig();
        server.InitFileTransferHandler(ft_cfg.server.save_dir,
                                       ft_cfg.shared_memory.name,
                                       ft_cfg.shared_memory.chunk_size,
                                       ft_cfg.shared_memory.batch_size,
                                       ft_cfg.server.journal_file);
        LOG(INFO) << "[ServerMain] FileTransferHandler initialized with journal: " << ft_cfg.server.journal_file;
        
        // 启用事件缓存（可选，但建议启用）
        server.enableEventCache(true);
        
        // 绑定到 FDBus（使用 svc:// 协议）
        std::string server_url = std::string(FDB_URL_SVC) + server_name;
        server.bind(server_url.c_str());
        LOG(INFO) << "[ServerMain] Server bound to: " << server_url;
        LOG(INFO) << "[ServerMain] Server is ready, waiting for client connections...";
        
        // 主循环：保持服务运行
        std::cout << "Server is running. Press Ctrl+C to stop.\n";
        while (g_running) {
            // 每秒检查一次退出标志
            sleep(1);
        }
        
        // 优雅退出
        LOG(INFO) << "[ServerMain] Stopping server...";
        server.unbind();
        LOG(INFO) << "[ServerMain] Server unbound";
        LOG(INFO) << "[ServerMain] Server object will be destroyed...";
    }
    LOG(INFO) << "[ServerMain] Server object destroyed";
    
    // 停止 Worker 线程
    worker.flush();
    worker.exit();
    LOG(INFO) << "[ServerMain] Worker thread stopped";
    
    // 停止 FDBus 上下文（这会清理所有 FDBus 线程）
    FDB_CONTEXT->destroy();
    LOG(INFO) << "[ServerMain] FDBus context destroyed";
    
    LOG(INFO) << "[ServerMain] ========== Server Stopped ==========";
    google::ShutdownGoogleLogging();
    
    return 0;
}
