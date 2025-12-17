#include "TestClient.h"
#include "TestListenerImpl.h"
#include "LogUtil.h"
#include "Config.h"
#include <glog/logging.h>
#include <fdbus/CBaseWorker.h>
#include <fdbus/CFdbContext.h>
#include <fdbus/common_defs.h>
#include <iostream>
#include <string>
#include <limits>

using namespace ipc::fdbus;
// 全局运行标志（用于检测服务器断开）
volatile bool g_client_running = true;
void ShowMenu() {
    std::cout << "\n========== Test Client Menu ==========" << std::endl;
    std::cout << "Set Operations:" << std::endl;
    std::cout << "  1. Set Bool" << std::endl;
    std::cout << "  2. Set Int" << std::endl;
    std::cout << "  3. Set Double" << std::endl;
    std::cout << "  4. Set String" << std::endl;
    std::cout << "  5. Set TestInfo" << std::endl;
    std::cout << "\nGet Operations:" << std::endl;
    std::cout << "  6. Get Bool" << std::endl;
    std::cout << "  7. Get Int" << std::endl;
    std::cout << "  8. Get Double" << std::endl;
    std::cout << "  9. Get String" << std::endl;
    std::cout << " 10. Get TestInfo" << std::endl;
    std::cout << "\nOther:" << std::endl;
    std::cout << "  0. Exit" << std::endl;
    std::cout << "======================================" << std::endl;
    std::cout << "Enter choice: ";
}

int main(int argc, char* argv[]) {
    // 加载配置（优先级：YAML > constexpr 默认值）
    auto& config = ClientConfig::GetInstance();
    const auto& common_cfg = config.GetCommonConfig();
    const auto& client_cfg = config.GetClientConfig();
    
    // 初始化日志系统（使用配置文件中的路径）
    LogUtil::Init("client", client_cfg.log.path);
    LOG(INFO) << "[ClientMain] ========== Client Starting ==========";
    LOG(INFO) << "[ClientMain] Service Name: " << common_cfg.service_name;
    LOG(INFO) << "[ClientMain] Log Path: " << client_cfg.log.path;
    LOG(INFO) << "[ClientMain] Connection Retry Interval: " << client_cfg.connection.retry_interval_ms << "ms";
    LOG(INFO) << "[ClientMain] Max Connection Attempts: " << client_cfg.connection.max_attempts;
    
    // 启动 FDBus 上下文
    FDB_CONTEXT->start();
    LOG(INFO) << "[ClientMain] FDBus context started";
    
    // 创建工作线程
    CBaseWorker worker;
    worker.start();
    LOG(INFO) << "[ClientMain] Worker thread started";
    
    // 创建监听器和客户端（放在单独作用域内，确保在日志关闭前析构）
    {
        TestListenerImpl listener;
        LOG(INFO) << "[ClientMain] Listener created";
        
        // 创建客户端并连接到服务器
        const char* client_name = "TestClient";
        TestClient client(client_name, &worker);
        client.SetListener(&listener);
        
        // 连接到服务器（使用 svc:// 协议）
        const char* server_name = common_cfg.service_name.c_str();
        std::string server_url = std::string(FDB_URL_SVC) + server_name;
        client.connect(server_url.c_str());
        LOG(INFO) << "[ClientMain] Connecting to server: " << server_url;
        
        // 等待连接建立（使用配置的超时参数）
        std::cout << "Waiting for connection to server..." << std::endl;
        int retry_interval_us = client_cfg.connection.retry_interval_ms * 1000;
        for (int i = 0; i < client_cfg.connection.max_attempts; ++i) {
            if (client.connected()) {
                break;
            }
            usleep(retry_interval_us);
        }
        
        if (!client.connected()) {
            std::cerr << "❌ Failed to connect to server after " 
                      << (client_cfg.connection.max_attempts * client_cfg.connection.retry_interval_ms / 1000.0) 
                      << " seconds!" << std::endl;
            LOG(ERROR) << "[ClientMain] Connection timeout";
            return 1;
        }
        
        // 订阅所有广播事件
        client.SubscribeEvents();
        
        std::cout << "📢 Event notifications will appear automatically when data changes." << std::endl;
        std::cout << "📝 Note: Event messages may appear between menu prompts.\n" << std::endl;
        
        // 主循环：显示菜单并处理用户输入
        bool running = true;
        while (running && g_client_running) {
        ShowMenu();
        
        int choice;
        std::cin >> choice;
        
        // 清除输入缓冲区
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        switch (choice) {
            case 1: {  // Set Bool
                std::cout << "Enter bool value (0/1): ";
                int value;
                if (!(std::cin >> value)) {
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    std::cout << "❌ Invalid input! Please enter a number." << std::endl;
                    break;
                }
                if (value != 0 && value != 1) {
                    std::cout << "❌ Invalid value! Please enter 0 or 1." << std::endl;
                    break;
                }
                bool result = client.SetTestBool(value != 0);
                std::cout << "Result: " << (result ? "✅ Success" : "❌ Failed") << std::endl;
                break;
            }
            
            case 2: {  // Set Int
                std::cout << "Enter int value: ";
                int value;
                if (!(std::cin >> value)) {
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    std::cout << "❌ Invalid input! Please enter a valid integer." << std::endl;
                    break;
                }
                bool result = client.SetTestInt(value);
                std::cout << "Result: " << (result ? "✅ Success" : "❌ Failed") << std::endl;
                break;
            }
            
            case 3: {  // Set Double
                std::cout << "Enter double value: ";
                double value;
                if (!(std::cin >> value)) {
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    std::cout << "❌ Invalid input! Please enter a valid number." << std::endl;
                    break;
                }
                bool result = client.SetTestDouble(value);
                std::cout << "Result: " << (result ? "✅ Success" : "❌ Failed") << std::endl;
                break;
            }
            
            case 4: {  // Set String
                std::cout << "Enter string value: ";
                std::string value;
                std::getline(std::cin, value);
                bool result = client.SetTestString(value);
                std::cout << "Result: " << (result ? "✅ Success" : "❌ Failed") << std::endl;
                break;
            }
            
            case 5: {  // Set TestInfo
                TestInfo info;
                std::cout << "Enter bool value (0/1): ";
                int bool_val;
                if (!(std::cin >> bool_val) || (bool_val != 0 && bool_val != 1)) {
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    std::cout << "❌ Invalid bool value! Please enter 0 or 1." << std::endl;
                    break;
                }
                info.bool_param = (bool_val != 0);
                
                std::cout << "Enter int value: ";
                if (!(std::cin >> info.int_param)) {
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    std::cout << "❌ Invalid int value!" << std::endl;
                    break;
                }
                
                std::cout << "Enter double value: ";
                if (!(std::cin >> info.double_param)) {
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    std::cout << "❌ Invalid double value!" << std::endl;
                    break;
                }
                
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Enter string value: ";
                std::getline(std::cin, info.string_param);
                
                bool result = client.SetTestInfo(info);
                std::cout << "Result: " << (result ? "✅ Success" : "❌ Failed") << std::endl;
                break;
            }
            
            case 6: {  // Get Bool
                bool value;
                if (client.GetTestBool(value)) {
                    std::cout << "✅ Bool value: " << (value ? "true" : "false") << std::endl;
                } else {
                    std::cout << "❌ Failed to get bool value" << std::endl;
                }
                break;
            }
            
            case 7: {  // Get Int
                int value;
                if (client.GetTestInt(value)) {
                    std::cout << "✅ Int value: " << value << std::endl;
                } else {
                    std::cout << "❌ Failed to get int value" << std::endl;
                }
                break;
            }
            
            case 8: {  // Get Double
                double value;
                if (client.GetTestDouble(value)) {
                    std::cout << "✅ Double value: " << value << std::endl;
                } else {
                    std::cout << "❌ Failed to get double value" << std::endl;
                }
                break;
            }
            
            case 9: {  // Get String
                std::string value;
                if (client.GetTestString(value)) {
                    std::cout << "✅ String value: \"" << value << "\"" << std::endl;
                } else {
                    std::cout << "❌ Failed to get string value" << std::endl;
                }
                break;
            }
            
            case 10: {  // Get TestInfo
                TestInfo value;
                if (client.GetTestInfo(value)) {
                    std::cout << "✅ TestInfo value:" << std::endl;
                    std::cout << "  - bool_param: " << (value.bool_param ? "true" : "false") << std::endl;
                    std::cout << "  - int_param: " << value.int_param << std::endl;
                    std::cout << "  - double_param: " << value.double_param << std::endl;
                    std::cout << "  - string_param: \"" << value.string_param << "\"" << std::endl;
                } else {
                    std::cout << "❌ Failed to get TestInfo value" << std::endl;
                }
                break;
            }
            
            case 0: {  // Exit
                std::cout << "Exiting..." << std::endl;
                running = false;
                break;
            }
            
            default:
                std::cout << "❌ Invalid choice, please try again." << std::endl;
                break;
        }
        }
        
        // 检查是否因为服务器断开而退出
        if (!g_client_running) {
            std::cout << "\n⚠️  Exiting due to server disconnection..." << std::endl;
            LOG(WARNING) << "[ClientMain] Exiting due to server disconnection";
        }
        
        // 清理资源
        LOG(INFO) << "[ClientMain] Disconnecting from server...";
        client.disconnect();
        LOG(INFO) << "[ClientMain] Client disconnected";
        LOG(INFO) << "[ClientMain] Client and listener objects will be destroyed...";
    }
    LOG(INFO) << "[ClientMain] Client and listener objects destroyed";
    
    // 停止 Worker 线程
    worker.flush();
    worker.exit();
    LOG(INFO) << "[ClientMain] Worker thread stopped";
    
    // 停止 FDBus 上下文
    FDB_CONTEXT->destroy();
    LOG(INFO) << "[ClientMain] FDBus context destroyed";
    
    LOG(INFO) << "[ClientMain] ========== Client Stopped ==========";
    google::ShutdownGoogleLogging();
    
    return 0;
}
