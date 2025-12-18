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

void TestServiceImpl::InitFileTransferHandler(const std::string& save_dir,
                                              const std::string& shm_name,
                                              size_t chunk_size,
                                              size_t batch_size) {
    LOG(INFO) << "[TestServiceImpl] Initializing FileTransferHandler: save_dir=" << save_dir
              << ", shm_name=" << shm_name
              << ", chunk_size=" << chunk_size
              << ", batch_size=" << batch_size;
    
    m_file_handler = std::make_unique<ipc::fdbus::FileTransferHandler>(
        save_dir, shm_name, chunk_size, batch_size
    );
}

bool TestServiceImpl::SendFile(unsigned char* file_buf, size_t file_size) {
    LOG(INFO) << "[TestServiceImpl] SendFile called with buffer size: " << file_size;
    
    // 验证参数
    if (!file_buf) {
        LOG(ERROR) << "[TestServiceImpl] file_buf is null";
        return false;
    }
    
    if (file_size != sizeof(FileTransferMetadata)) {
        LOG(ERROR) << "[TestServiceImpl] Invalid buffer size: expected " 
                   << sizeof(FileTransferMetadata) << ", got " << file_size;
        return false;
    }
    
    if (!m_file_handler) {
        LOG(ERROR) << "[TestServiceImpl] FileTransferHandler not initialized";
        return false;
    }
    
    // 从 file_buf 解析元数据（类型转换）
    const FileTransferMetadata* metadata = reinterpret_cast<const FileTransferMetadata*>(file_buf);
    
    std::string session_id(metadata->session_id);
    std::string file_name(metadata->file_name);
    std::string file_md5(metadata->file_md5);
    
    LOG(INFO) << "[TestServiceImpl] Parsed metadata: session=" << session_id
              << ", file=" << file_name << ", batch=[" << metadata->batch_start_index
              << "-" << (metadata->batch_start_index + metadata->batch_count - 1) << "]";
    
    // 1. 确保传输会话存在（支持断点续传）
    bool result = m_file_handler->StartSession(
        session_id, file_name, metadata->file_size, file_md5
    );
    if (!result) {
        LOG(ERROR) << "[TestServiceImpl] Failed to start/resume session";
        return false;
    }
    
    // 2. 批量接收数据块（从共享内存读取）
    result = m_file_handler->ReceiveBatch(
        session_id, metadata->batch_start_index, metadata->batch_count
    );
    if (!result) {
        LOG(ERROR) << "[TestServiceImpl] Failed to receive batch";
        return false;
    }
    
    // 3. 检查是否传输完成
    if (m_file_handler->IsTransferComplete(session_id)) {
        result = m_file_handler->CompleteTransfer(session_id);
        if (result) {
            LOG(INFO) << "[TestServiceImpl] File transfer completed successfully";
        } else {
            LOG(ERROR) << "[TestServiceImpl] Failed to complete transfer";
        }
    }
    
    return result;
}
