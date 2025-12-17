#include "FileTransferClient.h"
#include <glog/logging.h>
#include <fstream>
#include <cstring>
#include <sys/stat.h>
#include <libgen.h>

namespace ipc {
namespace fdbus {

FileTransferClient::FileTransferClient(const std::string& shm_name,
                                      size_t chunk_size,
                                      const std::string& journal_file)
    : m_shm_name(shm_name)
    , m_chunk_size(chunk_size)
    , m_journal(journal_file)
    , m_is_transferring(false) {
    
    LOG(INFO) << "FileTransferClient initialized: shm_name=" << shm_name
              << ", chunk_size=" << chunk_size << ", journal=" << journal_file;
    
    // 加载传输日志
    m_journal.Load();
    
    // 创建共享内存
    if (!m_shared_memory.Create(shm_name, chunk_size)) {
        LOG(WARNING) << "Failed to create shared memory, will retry on first transfer";
    }
}

FileTransferClient::~FileTransferClient() {
    // 清理共享内存
    m_shared_memory.Destroy();
}

bool FileTransferClient::SendFile(const std::string& file_path, bool resume) {
    LOG(INFO) << "SendFile called: file=" << file_path << ", resume=" << resume;
    
    if (m_is_transferring) {
        LOG(ERROR) << "Another transfer is in progress";
        return false;
    }
    
    // 检查文件是否存在
    struct stat file_stat;
    if (stat(file_path.c_str(), &file_stat) != 0) {
        LOG(ERROR) << "File not found: " << file_path;
        return false;
    }
    
    // 获取文件信息
    std::string file_name = GetFileName(file_path);
    size_t file_size = file_stat.st_size;
    
    LOG(INFO) << "File info: name=" << file_name << ", size=" << file_size;
    
    // 读取文件到内存
    std::vector<unsigned char> file_buffer;
    size_t actual_size = 0;
    if (!ReadFile(file_path, file_buffer, actual_size)) {
        LOG(ERROR) << "Failed to read file: " << file_path;
        return false;
    }
    
    // 计算 MD5
    std::string file_md5 = MD5Util::CalculateBufferMD5(file_buffer.data(), actual_size);
    if (file_md5.empty()) {
        LOG(ERROR) << "Failed to calculate MD5";
        return false;
    }
    
    LOG(INFO) << "File MD5: " << file_md5;
    
    // 计算总块数
    size_t total_chunks = (actual_size + m_chunk_size - 1) / m_chunk_size;
    
    LOG(INFO) << "Total chunks: " << total_chunks;
    
    // 检查是否有未完成的传输可以恢复
    FileTransferRecord record;
    std::string session_id;
    size_t start_chunk = 0;
    
    if (resume) {
        // 查找相同文件的未完成传输
        auto incomplete = m_journal.GetIncompleteRecords();
        for (const auto& r : incomplete) {
            if (r.file_path == file_path && r.file_md5 == file_md5) {
                record = r;
                session_id = r.session_id;
                start_chunk = r.completed_chunks;
                LOG(INFO) << "Resuming transfer: session=" << session_id
                         << ", completed_chunks=" << start_chunk;
                break;
            }
        }
    }
    
    // 如果没有找到可恢复的传输，创建新会话
    if (session_id.empty()) {
        session_id = TransferJournal::GenerateSessionId();
        
        record.session_id = session_id;
        record.file_path = file_path;
        record.file_name = file_name;
        record.file_md5 = file_md5;
        record.file_size = actual_size;
        record.total_chunks = total_chunks;
        record.completed_chunks = 0;
        record.chunk_status.resize(total_chunks, false);
        record.status = TransferStatus::PENDING;
        record.start_time = std::time(nullptr);
        record.last_update_time = record.start_time;
        
        // 添加到日志
        if (!m_journal.AddRecord(record)) {
            LOG(ERROR) << "Failed to add transfer record";
            return false;
        }
        
        LOG(INFO) << "Created new transfer session: " << session_id;
    }
    
    m_is_transferring = true;
    m_current_session_id = session_id;
    
    // 更新状态为 IN_PROGRESS
    record.status = TransferStatus::IN_PROGRESS;
    record.last_update_time = std::time(nullptr);
    m_journal.UpdateRecord(session_id, record);
    
    // 创建进度条
    ProgressBar progress(total_chunks, "Sending " + file_name);
    progress.Update(start_chunk);
    
    // 分块发送
    bool success = true;
    for (size_t i = start_chunk; i < total_chunks; ++i) {
        // 检查是否取消
        if (!m_is_transferring) {
            LOG(WARNING) << "Transfer canceled";
            success = false;
            break;
        }
        
        // 计算当前块的偏移和大小
        size_t offset = i * m_chunk_size;
        size_t chunk_size = std::min(m_chunk_size, actual_size - offset);
        
        // 发送块
        if (!SendChunk(i, &file_buffer[offset], chunk_size)) {
            LOG(ERROR) << "Failed to send chunk " << i;
            success = false;
            break;
        }
        
        // 更新记录
        record.chunk_status[i] = true;
        record.completed_chunks = i + 1;
        record.last_update_time = std::time(nullptr);
        m_journal.UpdateRecord(session_id, record);
        
        // 更新进度条
        progress.Increment();
    }
    
    m_is_transferring = false;
    
    if (success) {
        // 完成传输
        progress.Complete();
        
        record.status = TransferStatus::COMPLETED;
        record.last_update_time = std::time(nullptr);
        m_journal.UpdateRecord(session_id, record);
        
        LOG(INFO) << "File transfer completed successfully: " << file_path;
        return true;
    } else {
        // 传输失败
        record.status = TransferStatus::PAUSED;
        record.last_update_time = std::time(nullptr);
        record.error_message = "Transfer interrupted";
        m_journal.UpdateRecord(session_id, record);
        
        LOG(ERROR) << "File transfer failed: " << file_path;
        return false;
    }
}

void FileTransferClient::CancelTransfer() {
    LOG(INFO) << "CancelTransfer called";
    m_is_transferring = false;
}

std::vector<FileTransferRecord> FileTransferClient::GetIncompleteTransfers() {
    return m_journal.GetIncompleteRecords();
}

bool FileTransferClient::ResumeTransfer(const std::string& session_id) {
    LOG(INFO) << "ResumeTransfer called: session=" << session_id;
    
    // 获取记录
    FileTransferRecord record;
    if (!m_journal.GetRecord(session_id, record)) {
        LOG(ERROR) << "Session not found: " << session_id;
        return false;
    }
    
    // 恢复传输
    return SendFile(record.file_path, true);
}

bool FileTransferClient::ReadFile(const std::string& file_path,
                                 std::vector<unsigned char>& buffer,
                                 size_t& size) {
    LOG(INFO) << "Reading file: " << file_path;
    
    std::ifstream file(file_path, std::ios::binary);
    if (!file) {
        LOG(ERROR) << "Failed to open file: " << file_path;
        return false;
    }
    
    // 获取文件大小
    file.seekg(0, std::ios::end);
    size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    // 读取文件内容
    buffer.resize(size);
    file.read(reinterpret_cast<char*>(buffer.data()), size);
    
    if (!file) {
        LOG(ERROR) << "Failed to read file: " << file_path;
        return false;
    }
    
    file.close();
    
    LOG(INFO) << "File read successfully: " << size << " bytes";
    return true;
}

bool FileTransferClient::SendChunk(size_t chunk_index,
                                  const unsigned char* data,
                                  size_t size) {
    LOG(INFO) << "Sending chunk: index=" << chunk_index << ", size=" << size;
    
    // 确保共享内存已打开
    if (!m_shared_memory.IsOpen()) {
        if (!m_shared_memory.Create(m_shm_name, m_chunk_size)) {
            LOG(ERROR) << "Failed to create shared memory";
            return false;
        }
    }
    
    // 写入共享内存
    if (!m_shared_memory.Write(data, size, 0)) {
        LOG(ERROR) << "Failed to write to shared memory";
        return false;
    }
    
    // 注意：这里需要通过 FDBus 发送 IPC 通知给服务端
    // 实际的 FDBus 调用需要在 TestClient 中实现
    // 这里只是完成了共享内存的写入部分
    
    LOG(INFO) << "Chunk sent successfully";
    return true;
}

std::string FileTransferClient::GetFileName(const std::string& file_path) {
    // 使用 basename 提取文件名
    char* path_copy = strdup(file_path.c_str());
    char* file_name = basename(path_copy);
    std::string result(file_name);
    free(path_copy);
    return result;
}

}  // namespace fdbus
}  // namespace ipc
