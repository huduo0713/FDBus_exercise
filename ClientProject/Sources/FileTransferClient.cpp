#include "FileTransferClient.h"
#include "TestClient.h"
#include <glog/logging.h>
#include <fstream>
#include <cstring>
#include <sys/stat.h>
#include <libgen.h>
#include <fdbus/CFdbSimpleSerializer.h>
#include <chrono>
#include <iostream>
#include <cstdlib>  // for atexit

namespace ipc {
namespace fdbus {

// 全局指针用于atexit回调
static TransferJournal* g_journal = nullptr;

// atexit回调函数：异常退出时保存日志
static void OnAbnormalExit() {
    if (g_journal) {
        g_journal->ForceSave();
    }
}

FileTransferClient::FileTransferClient(TestClient* client,
                                      const std::string& shm_name,
                                      size_t chunk_size,
                                      size_t batch_size,
                                      const std::string& journal_file)
    : m_client(client)
    , m_shm_name(shm_name)
    , m_chunk_size(chunk_size)
    , m_batch_size(batch_size)
    , m_journal(journal_file)
    , m_is_transferring(false) {
    
    size_t shm_size = chunk_size * batch_size;  // 共享内存大小 = 块大小 × 批量大小
    LOG(INFO) << "FileTransferClient initialized: shm_name=" << shm_name
              << ", chunk_size=" << chunk_size << ", batch_size=" << batch_size
              << ", shm_size=" << shm_size << ", journal=" << journal_file;
    
    // 加载传输日志
    m_journal.Load();
    
    // 注册atexit回调，异常退出时保存断点续传日志
    g_journal = &m_journal;
    static bool atexit_registered = false;
    if (!atexit_registered) {
        std::atexit(OnAbnormalExit);
        atexit_registered = true;
        LOG(INFO) << "Registered atexit callback for journal save on abnormal exit";
    }
    
    // 创建共享内存（大小为批量传输所需）
    if (!m_shared_memory.Create(shm_name, shm_size)) {
        LOG(WARNING) << "Failed to create shared memory, will retry on first transfer";
    }
}

FileTransferClient::~FileTransferClient() {
    // 在析构前保存journal（如果有未完成的传输）
    if (g_journal == &m_journal) {
        m_journal.ForceSave();
        g_journal = nullptr;  // 清除全局指针，防止atexit访问已析构对象
    }
    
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
    bool is_resume = false;
    
    if (resume) {
        // 查找相同文件的未完成传输
        auto incomplete = m_journal.GetIncompleteRecords();
        for (const auto& r : incomplete) {
            if (r.file_path == file_path && r.file_md5 == file_md5) {
                record = r;
                session_id = r.session_id;  // 保持旧session_id
                start_chunk = r.completed_chunks;
                is_resume = true;
                LOG(INFO) << "Found incomplete transfer: session=" << session_id
                         << ", completed_chunks=" << start_chunk;
                break;
            }
        }
    }
    
    // 如果不是续传，创建新会话
    if (!is_resume) {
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
    } else {
        // 续传时更新时间戳即可
        record.last_update_time = std::time(nullptr);
        m_journal.UpdateRecord(session_id, record);
        
        LOG(INFO) << "Resuming transfer session: " << session_id;
    }
    
    m_is_transferring = true;
    m_current_session_id = session_id;
    
    // 设置当前会话信息（供 SendChunk 使用）
    m_current_file_name = file_name;
    m_current_file_md5 = file_md5;
    m_current_file_size = actual_size;
    m_current_total_chunks = total_chunks;
    
    // 更新状态为 IN_PROGRESS
    record.status = TransferStatus::IN_PROGRESS;
    record.last_update_time = std::time(nullptr);
    m_journal.UpdateRecord(session_id, record);
    
    // 记录开始时间用于计算速度
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // 注释掉进度条以测试性能
    // ProgressBar progress(total_chunks, "Sending " + file_name);
    // progress.Update(start_chunk);
    
    // 批量分块发送
    bool success = true;
    for (size_t batch_start = start_chunk; batch_start < total_chunks; batch_start += m_batch_size) {
        // 检查是否取消
        if (!m_is_transferring) {
            LOG(WARNING) << "Transfer canceled";
            success = false;
            break;
        }
        
        // 计算本批次的块数和实际数据大小
        size_t batch_count = std::min(m_batch_size, total_chunks - batch_start);
        size_t batch_start_offset = batch_start * m_chunk_size;
        size_t batch_data_size = std::min(batch_count * m_chunk_size, actual_size - batch_start_offset);
        
        // 一次性写入整个批次到共享内存（避免多次系统调用）
        if (!m_shared_memory.Write(&file_buffer[batch_start_offset], batch_data_size, 0)) {
            LOG(ERROR) << "Failed to write batch starting at chunk " << batch_start;
            success = false;
            break;
        }
        
        // 移除热路径日志以提升性能
        
        // 一次性发送本批次的IPC通知
        if (!SendChunk(batch_start, nullptr, batch_count)) {
            LOG(ERROR) << "Failed to send batch starting at chunk " << batch_start;
            
            // 🔍 检测服务端重启场景：如果是续传且第一批次就失败
            if (is_resume && batch_start == start_chunk && start_chunk > 0) {
                LOG(WARNING) << "Resume failed on first batch - Server may have restarted. "
                             << "Retrying from beginning...";
                
                // 清除旧的journal记录
                m_journal.DeleteRecord(session_id);
                
                // 递归调用，从头开始传输（resume=false）
                m_is_transferring = false;
                return SendFile(file_path, false);  // 重新开始
            }
            
            success = false;
            break;
        }
        
        // 更新记录（仅内存中更新，不写入磁盘，利用atexit机制保证异常退出时保存）
        for (size_t i = 0; i < batch_count; ++i) {
            record.chunk_status[batch_start + i] = true;
        }
        record.completed_chunks = batch_start + batch_count;
        record.last_update_time = std::time(nullptr);
        m_journal.UpdateRecord(session_id, record);  // 只在内存中更新，设置dirty标志
        
        // 注释掉进度条更新以测试性能
        // progress.Update(batch_start + batch_count);
    }
    
    m_is_transferring = false;
    
    // 计算传输速度
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    double seconds = duration.count() / 1000.0;
    double speed_mbps = (actual_size / (1024.0 * 1024.0)) / seconds;
    
    if (success) {
        // 完成传输，输出速度
        // progress.Complete();
        std::cout << "\n✅ Transfer completed: " << file_name 
                  << " (" << (actual_size / (1024.0 * 1024.0)) << " MB)"
                  << " in " << seconds << " seconds"
                  << " | Speed: " << speed_mbps << " MB/s" << std::endl;
        
        // 传输成功，删除journal记录（清空断点续传日志）
        m_journal.DeleteRecord(session_id);
        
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

bool FileTransferClient::SendChunk(size_t batch_start_index,
                                  const unsigned char* data,
                                  size_t batch_count) {
    // 移除热路径日志以提升性能
    
    // 确保共享内存已打开
    if (!m_shared_memory.IsOpen()) {
        size_t shm_size = m_chunk_size * m_batch_size;
        if (!m_shared_memory.Create(m_shm_name, shm_size)) {
            LOG(ERROR) << "Failed to create shared memory";
            return false;
        }
    }
    
    // 注意：数据已经在调用者处写入共享内存，这里只发送IPC通知
    
    // 通过 FDBus 发送 IPC 通知给服务端
    if (!m_client) {
        LOG(ERROR) << "TestClient not initialized";
        return false;
    }
    
    // 序列化元数据（包含批量信息）
    CFdbSimpleSerializer serializer;
    serializer << m_current_session_id 
               << m_current_file_name 
               << m_current_file_md5 
               << (uint64_t)m_current_file_size 
               << (uint32_t)m_current_total_chunks 
               << (uint32_t)batch_start_index  // 批次起始块索引
               << (uint32_t)batch_count;       // 本批次块数量
    
    // 调用 TestClient::SendFileMetadata 发送 IPC 消息（内部接口）
    if (!m_client->SendFileMetadata(const_cast<unsigned char*>(serializer.buffer()), serializer.bufferSize())) {
        LOG(ERROR) << "Failed to send IPC message";
        return false;
    }
    
    // 移除热路径日志以提升性能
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
