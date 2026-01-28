#include "TestClient.h"
#include "LogUtil.h"
#include "Config.h"
#include <glog/logging.h>
#include <fdbus/CFdbMessage.h>
#include <cstring>  // for std::memcpy
#include <unistd.h>  // for usleep
#include <iostream>  // for std::cout
#include <iostream>

using namespace ipc::fdbus;

TestClient::TestClient(const char* name, CBaseWorker* worker)
    : CBaseClient(name, worker)
    , m_listener(nullptr) {
    LOG(INFO) << "[TestClient] Client created with name: " << name;
    
    // 初始化 FileTransferClient（使用配置文件）
    auto& config = ClientConfig::GetInstance();
    auto& file_transfer_config = config.GetFileTransferConfig();
    
    m_file_transfer_client = std::make_unique<FileTransferClient>(
        this,  // 传递 this 指针
        file_transfer_config.shared_memory.name,
        file_transfer_config.shared_memory.chunk_size,
        file_transfer_config.shared_memory.batch_size,
        file_transfer_config.client.journal_file
    );
    
    LOG(INFO) << "[TestClient] FileTransferClient initialized";
}

TestClient::~TestClient() {
    LOG(INFO) << "[TestClient] Client destroyed";
}

void TestClient::SetListener(ITestListener* listener) {
    m_listener = listener;
    LOG(INFO) << "[TestClient] Listener set";
}

// ==================== Set 方法实现 ====================

bool TestClient::SetTestBool(bool param) {
    LOG(INFO) << "[TestClient] SetTestBool called with value: " << (param ? "true" : "false");
    
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(param);  // bool → uint8_t
    
    CFdbSimpleDeserializer reply_data;
    if (!InvokeSync(static_cast<FdbMsgCode_t>(MethodId::METHOD_SET_BOOL), serializer, reply_data)) {
        LOG(ERROR) << "[TestClient] SetTestBool failed";
        return false;
    }
    
    uint8_t result_byte;
    reply_data >> result_byte;
    bool result = static_cast<bool>(result_byte);
    
    LOG(INFO) << "[TestClient] SetTestBool returns: " << (result ? "true" : "false");
    return result;
}

bool TestClient::SetTestInt(int param) {
    LOG(INFO) << "[TestClient] SetTestInt called with value: " << param;
    
    CFdbSimpleSerializer serializer;
    serializer << static_cast<int32_t>(param);
    
    CFdbSimpleDeserializer reply_data;
    if (!InvokeSync(static_cast<FdbMsgCode_t>(MethodId::METHOD_SET_INT), serializer, reply_data)) {
        LOG(ERROR) << "[TestClient] SetTestInt failed";
        return false;
    }
    
    uint8_t result_byte;
    reply_data >> result_byte;
    bool result = static_cast<bool>(result_byte);
    
    LOG(INFO) << "[TestClient] SetTestInt returns: " << (result ? "true" : "false");
    return result;
}

bool TestClient::SetTestDouble(double param) {
    LOG(INFO) << "[TestClient] SetTestDouble called with value: " << param;
    
    // double → uint64_t (使用 memcpy)
    uint64_t value_bits;
    std::memcpy(&value_bits, &param, sizeof(double));
    
    CFdbSimpleSerializer serializer;
    serializer << value_bits;
    
    CFdbSimpleDeserializer reply_data;
    if (!InvokeSync(static_cast<FdbMsgCode_t>(MethodId::METHOD_SET_DOUBLE), serializer, reply_data)) {
        LOG(ERROR) << "[TestClient] SetTestDouble failed";
        return false;
    }
    
    uint8_t result_byte;
    reply_data >> result_byte;
    bool result = static_cast<bool>(result_byte);
    
    LOG(INFO) << "[TestClient] SetTestDouble returns: " << (result ? "true" : "false");
    return result;
}

bool TestClient::SetTestString(const std::string& param) {
    LOG(INFO) << "[TestClient] SetTestString called with value: \"" << param << "\"";
    
    CFdbSimpleSerializer serializer;
    serializer << param;
    
    CFdbSimpleDeserializer reply_data;
    if (!InvokeSync(static_cast<FdbMsgCode_t>(MethodId::METHOD_SET_STRING), serializer, reply_data)) {
        LOG(ERROR) << "[TestClient] SetTestString failed";
        return false;
    }
    
    uint8_t result_byte;
    reply_data >> result_byte;
    bool result = static_cast<bool>(result_byte);
    
    LOG(INFO) << "[TestClient] SetTestString returns: " << (result ? "true" : "false");
    return result;
}

bool TestClient::SetTestInfo(const TestInfo& param) {
    LOG(INFO) << "[TestClient] SetTestInfo called";
    
    // 序列化 TestInfo（bool 和 double 需要转换）
    uint64_t double_bits;
    std::memcpy(&double_bits, &param.double_param, sizeof(double));
    
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(param.bool_param)  // bool → uint8_t
               << param.int_param
               << double_bits                             // double → uint64_t
               << param.string_param;
    
    CFdbSimpleDeserializer reply_data;
    if (!InvokeSync(static_cast<FdbMsgCode_t>(MethodId::METHOD_SET_INFO), serializer, reply_data)) {
        LOG(ERROR) << "[TestClient] SetTestInfo failed";
        return false;
    }
    
    uint8_t result_byte;
    reply_data >> result_byte;
    bool result = static_cast<bool>(result_byte);
    
    LOG(INFO) << "[TestClient] SetTestInfo returns: " << (result ? "true" : "false");
    return result;
}

// ==================== Get 方法实现 ====================

bool TestClient::GetTestBool() const {
    LOG(INFO) << "[TestClient] GetTestBool called";
    
    CFdbSimpleSerializer serializer;  // 无参数
    CFdbSimpleDeserializer reply_data;
    
    // 注意：InvokeSync 是 non-const 方法，这里需要 const_cast
    auto* self = const_cast<TestClient*>(this);
    if (!self->InvokeSync(static_cast<FdbMsgCode_t>(MethodId::METHOD_GET_BOOL), serializer, reply_data)) {
        LOG(ERROR) << "[TestClient] GetTestBool failed";
        return false;
    }
    
    uint8_t value_byte;
    reply_data >> value_byte;
    bool result = static_cast<bool>(value_byte);
    
    LOG(INFO) << "[TestClient] GetTestBool returns: " << (result ? "true" : "false");
    return result;
}

int TestClient::GetTestInt() const {
    LOG(INFO) << "[TestClient] GetTestInt called";
    
    CFdbSimpleSerializer serializer;
    CFdbSimpleDeserializer reply_data;
    
    auto* self = const_cast<TestClient*>(this);
    if (!self->InvokeSync(static_cast<FdbMsgCode_t>(MethodId::METHOD_GET_INT), serializer, reply_data)) {
        LOG(ERROR) << "[TestClient] GetTestInt failed";
        return 0;  // 错误时返回默认值
    }
    
    int32_t value;
    reply_data >> value;
    
    LOG(INFO) << "[TestClient] GetTestInt returns: " << value;
    return value;
}

double TestClient::GetTestDouble() const {
    LOG(INFO) << "[TestClient] GetTestDouble called";
    
    CFdbSimpleSerializer serializer;
    CFdbSimpleDeserializer reply_data;
    
    auto* self = const_cast<TestClient*>(this);
    if (!self->InvokeSync(static_cast<FdbMsgCode_t>(MethodId::METHOD_GET_DOUBLE), serializer, reply_data)) {
        LOG(ERROR) << "[TestClient] GetTestDouble failed";
        return 0.0;  // 错误时返回默认值
    }
    
    uint64_t value_bits;
    reply_data >> value_bits;
    double result;
    std::memcpy(&result, &value_bits, sizeof(double));
    
    LOG(INFO) << "[TestClient] GetTestDouble returns: " << result;
    return result;
}

std::string TestClient::GetTestString() const {
    LOG(INFO) << "[TestClient] GetTestString called";
    
    CFdbSimpleSerializer serializer;
    CFdbSimpleDeserializer reply_data;
    
    auto* self = const_cast<TestClient*>(this);
    if (!self->InvokeSync(static_cast<FdbMsgCode_t>(MethodId::METHOD_GET_STRING), serializer, reply_data)) {
        LOG(ERROR) << "[TestClient] GetTestString failed";
        return "";  // 错误时返回空字符串
    }
    
    std::string result;
    reply_data >> result;
    
    LOG(INFO) << "[TestClient] GetTestString returns: \"" << result << "\"";
    return result;
}

TestInfo TestClient::GetTestInfo() const {
    LOG(INFO) << "[TestClient] GetTestInfo called";
    
    CFdbSimpleSerializer serializer;
    CFdbSimpleDeserializer reply_data;
    
    auto* self = const_cast<TestClient*>(this);
    if (!self->InvokeSync(static_cast<FdbMsgCode_t>(MethodId::METHOD_GET_INFO), serializer, reply_data)) {
        LOG(ERROR) << "[TestClient] GetTestInfo failed";
        return TestInfo();  // 错误时返回默认构造的对象
    }
    
    TestInfo result;
    uint8_t bool_byte;
    uint64_t double_bits;
    reply_data >> bool_byte >> result.int_param >> double_bits >> result.string_param;
    result.bool_param = static_cast<bool>(bool_byte);
    std::memcpy(&result.double_param, &double_bits, sizeof(double));
    
    LOG(INFO) << "[TestClient] GetTestInfo returns TestInfo";
    return result;
}

// ==================== 文件传输 ====================

bool TestClient::SendFile(unsigned char* file_buf, size_t file_size) {
    LOG(INFO) << "[TestClient] SendFile called with size: " << file_size;
    
    if (file_buf == nullptr || file_size == 0) {
        LOG(ERROR) << "[TestClient] Invalid file buffer or size";
        return false;
    }
    
    if (!m_file_transfer_client) {
        LOG(ERROR) << "[TestClient] FileTransferClient not initialized";
        return false;
    }
    
    // 将 file_buf 解释为文件路径字符串（通过 reinterpret_cast 传递）
    std::string file_path(reinterpret_cast<const char*>(file_buf), file_size);
    
    LOG(INFO) << "[TestClient] Interpreted file path: " << file_path;
    
    // 委托给 FileTransferClient 处理（默认支持断点续传）
    return m_file_transfer_client->SendFile(file_path, true);
}

bool TestClient::SendFileMetadata(unsigned char* metadata_buf, size_t metadata_size) {
    LOG(INFO) << "[TestClient] SendFileMetadata called with size: " << metadata_size;
    
    if (metadata_buf == nullptr || metadata_size == 0) {
        LOG(ERROR) << "[TestClient] Invalid metadata buffer or size";
        return false;
    }
    
    // 使用 CFdbSimpleSerializer 添加原始二进制数据
    CFdbSimpleSerializer serializer;
    serializer.addRawData(metadata_buf, metadata_size);
    
    CFdbSimpleDeserializer reply_data;
    if (!InvokeSync(static_cast<FdbMsgCode_t>(MethodId::METHOD_SEND_FILE), serializer, reply_data)) {
        LOG(ERROR) << "[TestClient] SendFileMetadata failed";
        return false;
    }
    
    uint8_t result_byte;
    reply_data >> result_byte;
    bool result = static_cast<bool>(result_byte);
    
    LOG(INFO) << "[TestClient] SendFileMetadata returns: " << (result ? "success" : "failed");
    return result;
}

std::vector<FileTransferRecord> TestClient::GetIncompleteTransfers() {
    if (!m_file_transfer_client) {
        LOG(ERROR) << "[TestClient] FileTransferClient not initialized";
        return {};
    }
    
    return m_file_transfer_client->GetIncompleteTransfers();
}

bool TestClient::ResumeTransfer(const std::string& session_id) {
    LOG(INFO) << "[TestClient] ResumeTransfer called: session=" << session_id;
    
    if (!m_file_transfer_client) {
        LOG(ERROR) << "[TestClient] FileTransferClient not initialized";
        return false;
    }
    
    return m_file_transfer_client->ResumeTransfer(session_id);
}

// ==================== 订阅与广播处理 ====================

void TestClient::SubscribeEvents() {
    LOG(INFO) << "[TestClient] Subscribing to all events";
    
    // 订阅所有广播事件
    CFdbMsgSubscribeList subscribe_list;
    addNotifyItem(subscribe_list, static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_BOOL_CHANGED));
    addNotifyItem(subscribe_list, static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_INT_CHANGED));
    addNotifyItem(subscribe_list, static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_DOUBLE_CHANGED));
    addNotifyItem(subscribe_list, static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_STRING_CHANGED));
    addNotifyItem(subscribe_list, static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_INFO_CHANGED));
    
    subscribe(subscribe_list);
    LOG(INFO) << "[TestClient] Subscribed to 5 event types";
}

void TestClient::onBroadcast(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    FdbMsgCode_t msg_code = msg->code();
    
    LOG(INFO) << "[TestClient] Received broadcast, code: " << msg_code;
    
    if (!m_listener) {
        LOG(WARNING) << "[TestClient] No listener set, ignoring broadcast";
        return;
    }
    
    CFdbSimpleDeserializer deserializer(msg->getPayloadBuffer(), msg->getPayloadSize());
    
    // 根据广播 ID 分发到对应的监听器方法
    if (msg_code == static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_BOOL_CHANGED)) {
        uint8_t value_byte;
        deserializer >> value_byte;
        bool value = static_cast<bool>(value_byte);
        m_listener->OnTestBoolChanged(value);
    }
    else if (msg_code == static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_INT_CHANGED)) {
        int32_t value;
        deserializer >> value;
        m_listener->OnTestIntChanged(value);
    }
    else if (msg_code == static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_DOUBLE_CHANGED)) {
        uint64_t value_bits;
        deserializer >> value_bits;
        double value;
        std::memcpy(&value, &value_bits, sizeof(double));
        m_listener->OnTestDoubleChanged(value);
    }
    else if (msg_code == static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_STRING_CHANGED)) {
        std::string value;
        deserializer >> value;
        m_listener->OnTestStringChanged(value);
    }
    else if (msg_code == static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_INFO_CHANGED)) {
        TestInfo value;
        uint8_t bool_byte;
        uint64_t double_bits;
        deserializer >> bool_byte >> value.int_param >> double_bits >> value.string_param;
        value.bool_param = static_cast<bool>(bool_byte);
        std::memcpy(&value.double_param, &double_bits, sizeof(double));
        m_listener->OnTestInfoChanged(value);
    }
    else {
        LOG(WARNING) << "[TestClient] Unknown broadcast code: " << msg_code;
    }
}

// ==================== 私有辅助方法 ====================

bool TestClient::InvokeSync(FdbMsgCode_t method_id, 
                           CFdbSimpleSerializer& serializer,
                           CFdbSimpleDeserializer& reply_data) {
    // FDBus 同步调用方式：创建 CBaseMessage 对象并保持引用
    CBaseJob::Ptr msg_ref(new CFdbMessage(method_id));
    
    // 调用 invoke，会阻塞直到收到回复
    invoke(msg_ref, serializer.buffer(), serializer.bufferSize());
    
    // 检查回复状态
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    if (msg->isStatus()) {
        // 收到错误状态
        int32_t error_code;
        std::string reason;
        msg->decodeStatus(error_code, reason);
        LOG(ERROR) << "[TestClient] Method " << method_id << " failed - code: " 
                   << error_code << ", reason: " << reason;
        return false;
    }
    
    // 解析回复数据
    reply_data.reset(msg->getPayloadBuffer(), msg->getPayloadSize());
    return true;
}

// ==================== 连接状态回调 ====================

void TestClient::onOnline(const CFdbOnlineInfo &info) {
    LOG(INFO) << "[TestClient] Connected to server - SessionID: " << info.mSid
              << ", FirstConnection: " << (info.mFirstOrLast ? "true" : "false");
    std::cout << "\n✅ Connected to server successfully!" << std::endl;
}

void TestClient::onOffline(const CFdbOnlineInfo &info) {
    LOG(WARNING) << "[TestClient] Disconnected from server - SessionID: " << info.mSid
                 << ", LastConnection: " << (info.mFirstOrLast ? "true" : "false");
    std::cout << "\n❌ Server disconnected! Saving transfer progress and exiting..." << std::endl;
    
    // 服务器断开，正常退出进程以触发atexit保存断点续传进度
    // std::exit(0) 会触发atexit回调，保存未完成的传输记录
    std::exit(0);
}
