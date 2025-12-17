#include "TestServiceImpl.h"
#include "DataStorage.h"
#include <glog/logging.h>

TestServiceImpl::TestServiceImpl() {
    LOG(INFO) << "[TestServiceImpl] Service implementation created";
}

TestServiceImpl::~TestServiceImpl() {
    LOG(INFO) << "[TestServiceImpl] Service implementation destroyed";
}

bool TestServiceImpl::SetTestBool(bool param) {
    LOG(INFO) << "[TestServiceImpl] SetTestBool called with value: " << (param ? "true" : "false");
    
    // 保存到数据存储
    DataStorage::GetInstance().SetBool(param);
    
    // 触发回调（用于广播）
    if (m_bool_changed_callback) {
        m_bool_changed_callback(param);
    }
    
    return true;
}

bool TestServiceImpl::SetTestInt(int param) {
    LOG(INFO) << "[TestServiceImpl] SetTestInt called with value: " << param;
    
    DataStorage::GetInstance().SetInt(param);
    
    if (m_int_changed_callback) {
        m_int_changed_callback(param);
    }
    
    return true;
}

bool TestServiceImpl::SetTestDouble(double param) {
    LOG(INFO) << "[TestServiceImpl] SetTestDouble called with value: " << param;
    
    DataStorage::GetInstance().SetDouble(param);
    
    if (m_double_changed_callback) {
        m_double_changed_callback(param);
    }
    
    return true;
}

bool TestServiceImpl::SetTestString(const std::string& param) {
    LOG(INFO) << "[TestServiceImpl] SetTestString called with value: \"" << param << "\"";
    
    DataStorage::GetInstance().SetString(param);
    
    if (m_string_changed_callback) {
        m_string_changed_callback(param);
    }
    
    return true;
}

bool TestServiceImpl::SetTestInfo(const TestInfo& param) {
    LOG(INFO) << "[TestServiceImpl] SetTestInfo called";
    
    // 更新 TestInfo 结构
    DataStorage::GetInstance().SetInfo(param);
    
    // 同时更新所有单个字段以保持同步
    DataStorage::GetInstance().SetBool(param.bool_param);
    DataStorage::GetInstance().SetInt(param.int_param);
    DataStorage::GetInstance().SetDouble(param.double_param);
    DataStorage::GetInstance().SetString(param.string_param);
    
    if (m_info_changed_callback) {
        m_info_changed_callback(param);
    }
    
    return true;
}

bool TestServiceImpl::GetTestBool() const {
    bool value = DataStorage::GetInstance().GetBool();
    LOG(INFO) << "[TestServiceImpl] GetTestBool returns: " << (value ? "true" : "false");
    return value;
}

int TestServiceImpl::GetTestInt() const {
    int value = DataStorage::GetInstance().GetInt();
    LOG(INFO) << "[TestServiceImpl] GetTestInt returns: " << value;
    return value;
}

double TestServiceImpl::GetTestDouble() const {
    double value = DataStorage::GetInstance().GetDouble();
    LOG(INFO) << "[TestServiceImpl] GetTestDouble returns: " << value;
    return value;
}

std::string TestServiceImpl::GetTestString() const {
    std::string value = DataStorage::GetInstance().GetString();
    LOG(INFO) << "[TestServiceImpl] GetTestString returns: \"" << value << "\"";
    return value;
}

TestInfo TestServiceImpl::GetTestInfo() const {
    TestInfo value = DataStorage::GetInstance().GetInfo();
    LOG(INFO) << "[TestServiceImpl] GetTestInfo returns TestInfo";
    return value;
}

void TestServiceImpl::RegisterBoolChangedCallback(BoolChangedCallback callback) {
    m_bool_changed_callback = callback;
}

void TestServiceImpl::RegisterIntChangedCallback(IntChangedCallback callback) {
    m_int_changed_callback = callback;
}

void TestServiceImpl::RegisterDoubleChangedCallback(DoubleChangedCallback callback) {
    m_double_changed_callback = callback;
}

void TestServiceImpl::RegisterStringChangedCallback(StringChangedCallback callback) {
    m_string_changed_callback = callback;
}

void TestServiceImpl::RegisterInfoChangedCallback(InfoChangedCallback callback) {
    m_info_changed_callback = callback;
}

bool TestServiceImpl::SendFile(unsigned char* file_buf, size_t file_size) {
    LOG(INFO) << "[TestServiceImpl] SendFile called with size: " << file_size;
    
    // 注意：这里只是接口层，实际的文件处理逻辑在 FileTransferHandler 中
    // TestServiceImpl 只是作为接口转发
    // 实际的处理会在 TestServer::HandleSendFile 中完成
    
    // 这里暂时返回 true，实际逻辑由 TestServer 处理
    return true;
}
