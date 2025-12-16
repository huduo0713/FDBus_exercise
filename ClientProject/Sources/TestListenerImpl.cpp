#include "TestListenerImpl.h"
#include <glog/logging.h>

void TestListenerImpl::OnTestBoolChanged(bool param) {
    std::cout << "\n[📢 Event] Bool Changed: " << (param ? "true" : "false") << std::endl;
    LOG(INFO) << "[TestListenerImpl] OnTestBoolChanged: " << (param ? "true" : "false");
    std::cout << "Enter choice: " << std::flush;  // 重新显示提示符
}

void TestListenerImpl::OnTestIntChanged(int param) {
    std::cout << "\n[📢 Event] Int Changed: " << param << std::endl;
    LOG(INFO) << "[TestListenerImpl] OnTestIntChanged: " << param;
    std::cout << "Enter choice: " << std::flush;
}

void TestListenerImpl::OnTestDoubleChanged(double param) {
    std::cout << "\n[📢 Event] Double Changed: " << param << std::endl;
    LOG(INFO) << "[TestListenerImpl] OnTestDoubleChanged: " << param;
    std::cout << "Enter choice: " << std::flush;
}

void TestListenerImpl::OnTestStringChanged(const std::string& param) {
    std::cout << "\n[📢 Event] String Changed: \"" << param << "\"" << std::endl;
    LOG(INFO) << "[TestListenerImpl] OnTestStringChanged: \"" << param << "\"";
    std::cout << "Enter choice: " << std::flush;
}

void TestListenerImpl::OnTestInfoChanged(const TestInfo& param) {
    std::cout << "\n[📢 Event] TestInfo Changed:" << std::endl;
    std::cout << "  - bool_param: " << (param.bool_param ? "true" : "false") << std::endl;
    std::cout << "  - int_param: " << param.int_param << std::endl;
    std::cout << "  - double_param: " << param.double_param << std::endl;
    std::cout << "  - string_param: \"" << param.string_param << "\"" << std::endl;
    
    LOG(INFO) << "[TestListenerImpl] OnTestInfoChanged: {bool=" << param.bool_param
              << ", int=" << param.int_param
              << ", double=" << param.double_param
              << ", string=\"" << param.string_param << "\"}";
    std::cout << "Enter choice: " << std::flush;
}
