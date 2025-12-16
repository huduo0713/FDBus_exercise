#include "TestClient.h"
#include "TestListenerImpl.h"
#include "LogUtil.h"
#include <glog/logging.h>
#include <fdbus/CBaseWorker.h>
#include <fdbus/CFdbContext.h>
#include <fdbus/common_defs.h>
#include <iostream>
#include <string>
#include <limits>

using namespace ipc::fdbus;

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
    // 初始化日志系统
    LogUtil::Init("client");
    LOG(INFO) << "[ClientMain] ========== Client Starting ==========";
    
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
        const char* server_name = "TestService";
        std::string server_url = std::string(FDB_URL_SVC) + server_name;
        client.connect(server_url.c_str());
        LOG(INFO) << "[ClientMain] Connecting to server: " << server_url;
        
        // 等待连接建立
        std::cout << "Waiting for connection to server..." << std::endl;
        sleep(3);
        
        // 订阅所有广播事件
        client.SubscribeEvents();
        
        std::cout << "\n✅ Connected to server!" << std::endl;
        std::cout << "📢 Event notifications will appear automatically when data changes." << std::endl;
        std::cout << "📝 Note: Event messages may appear between menu prompts.\n" << std::endl;
        
        // 主循环：显示菜单并处理用户输入
        bool running = true;
        while (running) {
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
                std::cin >> value;
                bool result = client.SetTestBool(value != 0);
                std::cout << "Result: " << (result ? "✅ Success" : "❌ Failed") << std::endl;
                break;
            }
            
            case 2: {  // Set Int
                std::cout << "Enter int value: ";
                int value;
                std::cin >> value;
                bool result = client.SetTestInt(value);
                std::cout << "Result: " << (result ? "✅ Success" : "❌ Failed") << std::endl;
                break;
            }
            
            case 3: {  // Set Double
                std::cout << "Enter double value: ";
                double value;
                std::cin >> value;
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
                std::cin >> bool_val;
                info.bool_param = (bool_val != 0);
                
                std::cout << "Enter int value: ";
                std::cin >> info.int_param;
                
                std::cout << "Enter double value: ";
                std::cin >> info.double_param;
                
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
