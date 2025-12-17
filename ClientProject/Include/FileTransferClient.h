#pragma once

#include <string>
#include <cstddef>
#include "SharedMemory.h"
#include "MD5Util.h"
#include "TransferJournal.h"
#include "ProgressBar.h"

// 前向声明（全局命名空间的 TestClient）
class TestClient;

namespace ipc {
namespace fdbus {

/**
 * @brief 客户端文件传输类
 * 
 * 负责：
 * 1. 读取文件到内存
 * 2. 计算文件 MD5
 * 3. 分块写入共享内存
 * 4. 通过 FDBus 发送文件数据
 * 5. 支持断点续传
 */
class FileTransferClient {
public:
    /**
     * @brief 构造函数
     * @param client FDBus 客户端指针（用于 IPC 调用）
     * @param shm_name 共享内存名称
     * @param chunk_size 块大小（字节）
     * @param batch_size 每批传输的块数
     * @param journal_file 传输日志文件路径
     */
    FileTransferClient(TestClient* client,
                      const std::string& shm_name,
                      size_t chunk_size,
                      size_t batch_size,
                      const std::string& journal_file);
    
    /**
     * @brief 析构函数
     */
    ~FileTransferClient();
    
    /**
     * @brief 发送文件
     * @param file_path 文件路径
     * @param resume 是否尝试恢复未完成的传输（如果存在）
     * @return 是否成功
     */
    bool SendFile(const std::string& file_path, bool resume = true);
    
    /**
     * @brief 取消当前传输
     */
    void CancelTransfer();
    
    /**
     * @brief 检查是否有未完成的传输
     * @return 未完成的传输记录列表
     */
    std::vector<FileTransferRecord> GetIncompleteTransfers();
    
    /**
     * @brief 恢复未完成的传输
     * @param session_id 会话 ID
     * @return 是否成功
     */
    bool ResumeTransfer(const std::string& session_id);

private:
    /**
     * @brief 读取文件到内存
     * @param file_path 文件路径
     * @param buffer 输出缓冲区
     * @param size 输出文件大小
     * @return 是否成功
     */
    bool ReadFile(const std::string& file_path,
                 std::vector<unsigned char>& buffer,
                 size_t& size);
    
    /**
     * @brief 发送文件块（使用当前会话信息）
     * @param chunk_index 块索引
     * @param data 块数据
     * @param size 块大小
     * @return 是否成功
     */
    bool SendChunk(size_t chunk_index,
                  const unsigned char* data,
                  size_t size);
    
    /**
     * @brief 获取文件名（从路径中提取）
     * @param file_path 文件路径
     * @return 文件名
     */
    static std::string GetFileName(const std::string& file_path);

    // 成员变量
    TestClient* m_client;               ///< FDBus 客户端指针
    std::string m_shm_name;             ///< 共享内存名称
    size_t m_chunk_size;                ///< 块大小
    size_t m_batch_size;                ///< 每批传输的块数
    SharedMemory m_shared_memory;       ///< 共享内存对象
    TransferJournal m_journal;          ///< 传输日志
    bool m_is_transferring;             ///< 是否正在传输
    
    // 当前传输会话信息（用于 SendChunk）
    std::string m_current_session_id;
    std::string m_current_file_name;
    std::string m_current_file_md5;
    size_t m_current_file_size;
    size_t m_current_total_chunks;
};

}  // namespace fdbus
}  // namespace ipc
