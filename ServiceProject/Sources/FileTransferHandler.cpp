#include "FileTransferHandler.h"
#include <glog/logging.h>
#include <fstream>
#include <cstring>
#include <sys/stat.h>
#include <sys/types.h>

namespace ipc {
namespace fdbus {

FileTransferHandler::FileTransferHandler(const std::string& save_dir,
                                         const std::string& shm_name,
                                         size_t chunk_size,
                                         size_t batch_size,
                                         const std::string& journal_file)
    : m_save_dir(save_dir)
    , m_shm_name(shm_name)
    , m_chunk_size(chunk_size)
    , m_batch_size(batch_size) {
    
    size_t shm_size = chunk_size * batch_size;  // 共享内存大小 = 块大小 × 批量大小
    LOG(INFO) << "FileTransferHandler initialized (stateless receiver): save_dir=" << save_dir
              << ", shm_name=" << shm_name << ", chunk_size=" << chunk_size
              << ", batch_size=" << batch_size << ", shm_size=" << shm_size;
    LOG(INFO) << "Server-side journal disabled - client controls resume logic";
    
    // 创建保存目录（如果不存在）
    mkdir(save_dir.c_str(), 0755);
    
    // 打开共享内存（服务端打开，客户端创建）
    if (!m_shared_memory.Open(shm_name, shm_size)) {
        LOG(WARNING) << "Failed to open shared memory, will retry on first transfer";
    }
}

FileTransferHandler::~FileTransferHandler() {
    // 清理所有会话
    m_sessions.clear();
    
    // 关闭共享内存
    m_shared_memory.Close();
}

bool FileTransferHandler::StartSession(const std::string& session_id,
                                      const std::string& file_name,
                                      size_t file_size,
                                      const std::string& file_md5) {
    LOG(INFO) << "Starting file transfer session: " << session_id
              << ", file=" << file_name << ", size=" << file_size
              << ", md5=" << file_md5;
    
    // 检查是否已存在会话（幂等性：如果已存在且参数一致，返回成功）
    auto it = m_sessions.find(session_id);
    if (it != m_sessions.end()) {
        const auto& existing = it->second;
        if (existing.file_name == file_name && 
            existing.expected_md5 == file_md5 && 
            existing.total_size == file_size) {
            LOG(INFO) << "Session already exists with matching parameters, continuing: " << session_id;
            return true;  // 幂等：参数一致，返回成功
        } else {
            LOG(ERROR) << "Session exists but parameters mismatch: " << session_id;
            return false;
        }
    }
    
    // 创建新会话（服务端重启后的情况）
    FileTransferSession session;
    session.session_id = session_id;
    session.file_name = file_name;
    session.expected_md5 = file_md5;
    session.total_size = file_size;
    session.total_chunks = (file_size + m_chunk_size - 1) / m_chunk_size;
    session.received_chunks = 0;
    session.buffer.resize(file_size);
    session.chunk_status.resize(session.total_chunks, false);
    
    m_sessions[session_id] = session;
    
    LOG(INFO) << "Session created: total_chunks=" << session.total_chunks;
    return true;
}

bool FileTransferHandler::ReceiveChunk(const std::string& session_id,
                                      size_t chunk_index,
                                      const unsigned char* data,
                                      size_t size) {
    LOG(INFO) << "Receiving chunk: session=" << session_id
              << ", index=" << chunk_index << ", size=" << size;
    
    // 查找会话
    auto it = m_sessions.find(session_id);
    if (it == m_sessions.end()) {
        LOG(ERROR) << "Session not found: " << session_id;
        return false;
    }
    
    FileTransferSession& session = it->second;
    
    // 检查块索引
    if (chunk_index >= session.total_chunks) {
        LOG(ERROR) << "Invalid chunk index: " << chunk_index
                   << ", total_chunks=" << session.total_chunks;
        return false;
    }
    
    // 检查是否已接收
    if (session.chunk_status[chunk_index]) {
        LOG(WARNING) << "Chunk already received: " << chunk_index;
        return true;  // 重复接收不算错误
    }
    
    // 计算偏移量
    size_t offset = chunk_index * m_chunk_size;
    size_t copy_size = std::min(size, session.total_size - offset);
    
    // 复制数据到缓冲区
    std::memcpy(&session.buffer[offset], data, copy_size);
    
    // 更新状态
    session.chunk_status[chunk_index] = true;
    session.received_chunks++;
    
    LOG(INFO) << "Chunk received: " << session.received_chunks
              << "/" << session.total_chunks;
    
    return true;
}

bool FileTransferHandler::ReceiveBatch(const std::string& session_id,
                                       size_t batch_start_index,
                                       size_t batch_count) {
    // 移除热路径日志以提升性能
    
    // 查找会话
    auto it = m_sessions.find(session_id);
    if (it == m_sessions.end()) {
        LOG(ERROR) << "Session not found: " << session_id;
        return false;
    }
    
    auto& session = it->second;
    
    // 🔍 检测断点续传异常：客户端续传但服务端已重启
    // 如果客户端发送的起始块 > 0，但服务端接收块数为 0，说明服务端重启了
    if (batch_start_index > 0 && session.received_chunks == 0) {
        LOG(ERROR) << "Resume attempt detected but server has no previous data! "
                   << "batch_start_index=" << batch_start_index 
                   << ", received_chunks=" << session.received_chunks
                   << " - Server may have restarted. Client should restart from beginning.";
        return false;  // 明确拒绝，让客户端知道需要重传
    }
    
    // 确保共享内存已打开
    if (!m_shared_memory.IsOpen()) {
        size_t shm_size = m_chunk_size * m_batch_size;
        if (!m_shared_memory.Open(m_shm_name, shm_size)) {
            LOG(ERROR) << "Failed to open shared memory";
            return false;
        }
    }
    
    // 计算批次数据大小和目标偏移
    size_t batch_start_offset = batch_start_index * m_chunk_size;
    size_t batch_data_size = std::min(batch_count * m_chunk_size, 
                                      session.total_size - batch_start_offset);
    
    // 一次性从共享内存读取整个批次（避免多次系统调用）
    if (!m_shared_memory.Read(&session.buffer[batch_start_offset], batch_data_size, 0)) {
        LOG(ERROR) << "Failed to read batch from shared memory";
        return false;
    }
    
    // 移除热路径日志以提升性能
    
    // 批量更新块状态
    for (size_t i = 0; i < batch_count; ++i) {
        size_t chunk_index = batch_start_index + i;
        
        if (chunk_index >= session.total_chunks) {
            LOG(WARNING) << "Chunk index out of range: " << chunk_index;
            break;
        }
        
        if (!session.chunk_status[chunk_index]) {
            session.chunk_status[chunk_index] = true;
            session.received_chunks++;
        }
    }
    
    // 服务端无状态，不记录journal（客户端负责断点续传）
    
    return true;
}

bool FileTransferHandler::IsTransferComplete(const std::string& session_id) const {
    auto it = m_sessions.find(session_id);
    if (it == m_sessions.end()) {
        return false;
    }
    
    const auto& session = it->second;
    return session.received_chunks == session.total_chunks;
}

bool FileTransferHandler::CompleteTransfer(const std::string& session_id) {
    LOG(INFO) << "Completing file transfer: " << session_id;
    
    // 查找会话
    auto it = m_sessions.find(session_id);
    if (it == m_sessions.end()) {
        LOG(ERROR) << "Session not found: " << session_id;
        return false;
    }
    
    FileTransferSession& session = it->second;
    
    // 检查是否所有块都已接收
    if (session.received_chunks != session.total_chunks) {
        LOG(ERROR) << "Not all chunks received: " << session.received_chunks
                   << "/" << session.total_chunks;
        return false;
    }
    
    // 计算 MD5
    std::string actual_md5 = MD5Util::CalculateBufferMD5(
        session.buffer.data(), session.total_size);
    
    if (actual_md5.empty()) {
        LOG(ERROR) << "Failed to calculate MD5";
        return false;
    }
    
    LOG(INFO) << "MD5 calculated: expected=" << session.expected_md5
              << ", actual=" << actual_md5;
    
    // 校验 MD5
    if (!MD5Util::CompareMD5(session.expected_md5, actual_md5)) {
        LOG(ERROR) << "MD5 mismatch! File corrupted.";
        return false;
    }
    
    // 保存文件
    std::string file_path = m_save_dir + "/" + session.file_name;
    if (!SaveFile(file_path, session.buffer.data(), session.total_size)) {
        LOG(ERROR) << "Failed to save file: " << file_path;
        return false;
    }
    
    LOG(INFO) << "File transfer completed successfully: " << file_path;
    
    // 清理会话（服务端无状态，不记录journal）
    m_sessions.erase(it);
    
    return true;
}

void FileTransferHandler::CancelTransfer(const std::string& session_id) {
    LOG(INFO) << "Canceling file transfer: " << session_id;
    
    auto it = m_sessions.find(session_id);
    if (it != m_sessions.end()) {
        m_sessions.erase(it);
        LOG(INFO) << "Session canceled";
    } else {
        LOG(WARNING) << "Session not found: " << session_id;
    }
}

double FileTransferHandler::GetProgress(const std::string& session_id) const {
    auto it = m_sessions.find(session_id);
    if (it == m_sessions.end()) {
        return -1.0;
    }
    
    const FileTransferSession& session = it->second;
    if (session.total_chunks == 0) {
        return 0.0;
    }
    
    return static_cast<double>(session.received_chunks) / session.total_chunks * 100.0;
}

bool FileTransferHandler::SaveFile(const std::string& file_path,
                                  const unsigned char* data,
                                  size_t size) {
    LOG(INFO) << "Saving file: " << file_path << ", size: " << size;
    
    std::ofstream file(file_path, std::ios::binary);
    if (!file) {
        LOG(ERROR) << "Failed to open file for writing: " << file_path;
        return false;
    }
    
    file.write(reinterpret_cast<const char*>(data), size);
    
    if (!file) {
        LOG(ERROR) << "Failed to write file: " << file_path;
        return false;
    }
    
    file.close();
    
    LOG(INFO) << "File saved successfully: " << file_path;
    return true;
}

}  // namespace fdbus
}  // namespace ipc
