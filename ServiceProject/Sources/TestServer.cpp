#include "TestServer.h"
#include "LogUtil.h"
#include "SharedMemory.h"
#include <glog/logging.h>
#include <fdbus/CFdbMessage.h>
#include <cstring>  // for std::memcpy

using namespace ipc::fdbus;

TestServer::TestServer(const char* name, CBaseWorker* worker)
    : CBaseServer(name, worker) {
    LOG(INFO) << "[TestServer] Server created with name: " << name;
}

TestServer::~TestServer() {
    LOG(INFO) << "[TestServer] Server destroyed";
}

void TestServer::InitFileTransferHandler(const std::string& save_dir,
                                         const std::string& shm_name,
                                         size_t chunk_size,
                                         size_t batch_size,
                                         const std::string& journal_file) {
    m_shm_name = shm_name;
    m_chunk_size = chunk_size;
    m_file_handler = std::make_unique<FileTransferHandler>(save_dir, shm_name, chunk_size, batch_size, journal_file);
    LOG(INFO) << "[TestServer] FileTransferHandler initialized: save_dir=" << save_dir
              << ", shm_name=" << shm_name << ", chunk_size=" << chunk_size
              << ", batch_size=" << batch_size << ", journal=" << journal_file;
}

// ==================== FDBus 回调函数 ====================

void TestServer::onInvoke(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    FdbMsgCode_t method_id = msg->code();
    
    LOG(INFO) << "[TestServer] Received method call, ID: " << method_id;
    
    // 根据方法 ID 分发到相应的处理函数
    switch (static_cast<MethodId>(method_id)) {
        case MethodId::METHOD_SET_BOOL:
            HandleSetBool(msg_ref);
            break;
        case MethodId::METHOD_SET_INT:
            HandleSetInt(msg_ref);
            break;
        case MethodId::METHOD_SET_DOUBLE:
            HandleSetDouble(msg_ref);
            break;
        case MethodId::METHOD_SET_STRING:
            HandleSetString(msg_ref);
            break;
        case MethodId::METHOD_SET_INFO:
            HandleSetInfo(msg_ref);
            break;
        case MethodId::METHOD_GET_BOOL:
            HandleGetBool(msg_ref);
            break;
        case MethodId::METHOD_GET_INT:
            HandleGetInt(msg_ref);
            break;
        case MethodId::METHOD_GET_DOUBLE:
            HandleGetDouble(msg_ref);
            break;
        case MethodId::METHOD_GET_STRING:
            HandleGetString(msg_ref);
            break;
        case MethodId::METHOD_GET_INFO:
            HandleGetInfo(msg_ref);
            break;
        case MethodId::METHOD_SEND_FILE:
            HandleSendFile(msg_ref);
            break;
        default:
            LOG(WARNING) << "[TestServer] Unknown method ID: " << method_id;
            break;
    }
}

void TestServer::onSubscribe(CBaseJob::Ptr& msg_ref) {
    // auto msg = castToMessage<CFdbMessage*>(msg_ref);  // 暂未使用
    LOG(INFO) << "[TestServer] Client subscribed to events";
}

// ==================== Set 方法处理函数 ====================

void TestServer::HandleSetBool(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    
    // 解析参数
    CFdbSimpleDeserializer deserializer(msg->getPayloadBuffer(), msg->getPayloadSize());
    uint8_t value_byte;
    deserializer >> value_byte;
    bool value = static_cast<bool>(value_byte);
    
    LOG(INFO) << "[TestServer] HandleSetBool: " << (value ? "true" : "false");
    
    // 调用业务逻辑
    bool result = m_service_impl.SetTestBool(value);
    
    // 回复客户端
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(result);
    msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize(), "SetBool result");
    
    // 广播变更
    if (result) {
        BroadcastBoolChanged(value);
    }
}

void TestServer::HandleSetInt(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    
    CFdbSimpleDeserializer deserializer(msg->getPayloadBuffer(), msg->getPayloadSize());
    int32_t value;
    deserializer >> value;
    
    LOG(INFO) << "[TestServer] HandleSetInt: " << value;
    
    bool result = m_service_impl.SetTestInt(value);
    
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(result);
    msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize());
    
    if (result) {
        BroadcastIntChanged(value);
    }
}

void TestServer::HandleSetDouble(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    
    CFdbSimpleDeserializer deserializer(msg->getPayloadBuffer(), msg->getPayloadSize());
    uint64_t value_bits;
    deserializer >> value_bits;
    double value;
    std::memcpy(&value, &value_bits, sizeof(double));
    
    LOG(INFO) << "[TestServer] HandleSetDouble: " << value;
    
    bool result = m_service_impl.SetTestDouble(value);
    
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(result);
    msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize());
    
    if (result) {
        BroadcastDoubleChanged(value);
    }
}

void TestServer::HandleSetString(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    
    CFdbSimpleDeserializer deserializer(msg->getPayloadBuffer(), msg->getPayloadSize());
    std::string value;
    deserializer >> value;
    
    LOG(INFO) << "[TestServer] HandleSetString: \"" << value << "\"";
    
    bool result = m_service_impl.SetTestString(value);
    
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(result);
    msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize());
    
    if (result) {
        BroadcastStringChanged(value);
    }
}

void TestServer::HandleSetInfo(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    
    CFdbSimpleDeserializer deserializer(msg->getPayloadBuffer(), msg->getPayloadSize());
    TestInfo value;
    uint8_t bool_byte;
    uint64_t double_bits;
    deserializer >> bool_byte >> value.int_param 
                 >> double_bits >> value.string_param;
    value.bool_param = static_cast<bool>(bool_byte);
    std::memcpy(&value.double_param, &double_bits, sizeof(double));
    
    LOG(INFO) << "[TestServer] HandleSetInfo: bool=" << value.bool_param 
              << ", int=" << value.int_param 
              << ", double=" << value.double_param 
              << ", string=\"" << value.string_param << "\"";
    
    bool result = m_service_impl.SetTestInfo(value);
    
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(result);
    msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize());
    
    if (result) {
        BroadcastInfoChanged(value);
    }
}

// ==================== Get 方法处理函数 ====================

void TestServer::HandleGetBool(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    
    LOG(INFO) << "[TestServer] HandleGetBool";
    
    bool value = m_service_impl.GetTestBool();
    
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(value);
    msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize());
    
    LOG(INFO) << "[TestServer] HandleGetBool returns: " << (value ? "true" : "false");
}

void TestServer::HandleGetInt(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    
    LOG(INFO) << "[TestServer] HandleGetInt";
    
    int32_t value = m_service_impl.GetTestInt();
    
    CFdbSimpleSerializer serializer;
    serializer << value;  // 直接序列化 int32_t
    msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize());
    
    LOG(INFO) << "[TestServer] HandleGetInt returns: " << value;
}

void TestServer::HandleGetDouble(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    
    LOG(INFO) << "[TestServer] HandleGetDouble";
    
    double value = m_service_impl.GetTestDouble();
    
    uint64_t value_bits;
    std::memcpy(&value_bits, &value, sizeof(double));
    
    CFdbSimpleSerializer serializer;
    serializer << value_bits;
    msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize());
    
    LOG(INFO) << "[TestServer] HandleGetDouble returns: " << value;
}

void TestServer::HandleGetString(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    
    LOG(INFO) << "[TestServer] HandleGetString";
    
    std::string value = m_service_impl.GetTestString();
    
    CFdbSimpleSerializer serializer;
    serializer << value;
    msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize());
    
    LOG(INFO) << "[TestServer] HandleGetString returns: \"" << value << "\"";
}

void TestServer::HandleGetInfo(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    
    LOG(INFO) << "[TestServer] HandleGetInfo";
    
    TestInfo value = m_service_impl.GetTestInfo();
    
    uint64_t double_bits;
    std::memcpy(&double_bits, &value.double_param, sizeof(double));
    
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(value.bool_param) << value.int_param 
               << double_bits << value.string_param;
    msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize());
    
    LOG(INFO) << "[TestServer] HandleGetInfo returns TestInfo";
}

// ==================== 广播函数 ====================

void TestServer::BroadcastBoolChanged(bool value) {
    LOG(INFO) << "[TestServer] Broadcasting BoolChanged: " << (value ? "true" : "false");
    
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(value);
    
    broadcast(static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_BOOL_CHANGED), serializer.buffer(), serializer.bufferSize());
}

void TestServer::BroadcastIntChanged(int value) {
    LOG(INFO) << "[TestServer] Broadcasting IntChanged: " << value;
    
    CFdbSimpleSerializer serializer;
    serializer << static_cast<int32_t>(value);
    
    broadcast(static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_INT_CHANGED), serializer.buffer(), serializer.bufferSize());
}

void TestServer::BroadcastDoubleChanged(double value) {
    LOG(INFO) << "[TestServer] Broadcasting DoubleChanged: " << value;
    
    uint64_t value_bits;
    std::memcpy(&value_bits, &value, sizeof(double));
    
    CFdbSimpleSerializer serializer;
    serializer << value_bits;
    
    broadcast(static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_DOUBLE_CHANGED), serializer.buffer(), serializer.bufferSize());
}

void TestServer::BroadcastStringChanged(const std::string& value) {
    LOG(INFO) << "[TestServer] Broadcasting StringChanged: \"" << value << "\"";
    
    CFdbSimpleSerializer serializer;
    serializer << value;
    
    broadcast(static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_STRING_CHANGED), serializer.buffer(), serializer.bufferSize());
}

void TestServer::BroadcastInfoChanged(const TestInfo& value) {
    LOG(INFO) << "[TestServer] Broadcasting InfoChanged";
    
    uint64_t double_bits;
    std::memcpy(&double_bits, &value.double_param, sizeof(double));
    
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(value.bool_param) << value.int_param 
               << double_bits << value.string_param;
    
    broadcast(static_cast<FdbMsgCode_t>(BroadcastId::BROADCAST_INFO_CHANGED), serializer.buffer(), serializer.bufferSize());
}

// ==================== 文件传输处理函数 ====================

void TestServer::HandleSendFile(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    
    LOG(INFO) << "[TestServer] HandleSendFile called";
    
    if (!m_file_handler) {
        LOG(ERROR) << "[TestServer] FileTransferHandler not initialized";
        CFdbSimpleSerializer serializer;
        serializer << static_cast<uint8_t>(false);
        msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize(), "Handler not initialized");
        return;
    }
    
    // 解析 IPC 消息中的元数据
    CFdbSimpleDeserializer deserializer(msg->getPayloadBuffer(), msg->getPayloadSize());
    
    std::string session_id;
    std::string file_name;
    std::string file_md5;
    uint64_t file_size;
    uint32_t total_chunks;
    uint32_t batch_start_index;
    uint32_t batch_count;
    
    try {
        deserializer >> session_id >> file_name >> file_md5 
                     >> file_size >> total_chunks >> batch_start_index >> batch_count;
    } catch (...) {
        LOG(ERROR) << "[TestServer] Failed to parse message";
        CFdbSimpleSerializer serializer;
        serializer << static_cast<uint8_t>(false);
        msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize(), "Parse failed");
        return;
    }
    
    // 移除热路径日志以提升性能（只保留开始和结束日志）
    
    bool result = false;
    
    // 确保传输会话存在（支持断点续传）
    // 利用StartSession的幂等性：如果session存在则直接返回成功，不存在则创建
    result = m_file_handler->StartSession(session_id, file_name, 
                                         static_cast<size_t>(file_size), file_md5);
    if (!result) {
        LOG(ERROR) << "[TestServer] Failed to start/resume session";
        CFdbSimpleSerializer serializer;
        serializer << static_cast<uint8_t>(false);
        msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize(), "Start session failed");
        return;
    }
    
    // 批量接收数据块（从共享内存批量读取）
    result = m_file_handler->ReceiveBatch(session_id, batch_start_index, batch_count);
    
    if (!result) {
        LOG(ERROR) << "[TestServer] Failed to receive batch starting at " << batch_start_index;
        CFdbSimpleSerializer serializer;
        serializer << static_cast<uint8_t>(false);
        msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize(), "Receive batch failed");
        return;
    }
    
    // 检查是否所有块都已接收完成（支持断点续传）
    if (m_file_handler->IsTransferComplete(session_id)) {
        result = m_file_handler->CompleteTransfer(session_id);
        if (result) {
            LOG(INFO) << "[TestServer] File transfer completed successfully";
        } else {
            LOG(ERROR) << "[TestServer] Failed to complete transfer (MD5 mismatch or save failed)";
        }
    }
    
    // 回复客户端
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(result);
    msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize());
    
    // 移除热路径日志以提升性能
}
