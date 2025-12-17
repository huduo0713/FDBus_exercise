#pragma once

#include <string>
#include <cstddef>
#include <vector>
#include <map>
#include "SharedMemory.h"
#include "MD5Util.h"

namespace ipc {
namespace fdbus {

/**
 * @brief 文件传输会话信息
 */
struct FileTransferSession {
    std::string session_id;           ///< 会话 ID
    std::string file_name;            ///< 文件名
    std::string expected_md5;         ///< 预期的 MD5 值
    size_t total_size;                ///< 文件总大小
    size_t total_chunks;              ///< 总块数
    size_t received_chunks;           ///< 已接收块数
    std::vector<unsigned char> buffer;  ///< 文件缓冲区
    std::vector<bool> chunk_status;   ///< 块状态（true=已接收）
    
    FileTransferSession()
        : total_size(0)
        , total_chunks(0)
        , received_chunks(0) {
    }
};

/**
 * @brief 服务端文件传输处理器
 * 
 * 负责：
 * 1. 从共享内存读取文件块
 * 2. 组装完整文件
 * 3. MD5 校验
 * 4. 保存到目标目录
 */
class FileTransferHandler {
public:
    /**
     * @brief 构造函数
     * @param save_dir 文件保存目录
     * @param shm_name 共享内存名称
     * @param chunk_size 块大小（字节）
     * @param batch_size 每批传输的块数
     * @param journal_file 传输日志文件路径
     */
    FileTransferHandler(const std::string& save_dir,
                       const std::string& shm_name,
                       size_t chunk_size,
                       size_t batch_size,
                       const std::string& journal_file = "");
    
    /**
     * @brief 析构函数
     */
    ~FileTransferHandler();
    
    /**
     * @brief 开始新的文件传输会话
     * @param session_id 会话 ID
     * @param file_name 文件名
     * @param file_size 文件大小
     * @param file_md5 文件 MD5
     * @return 是否成功
     */
    bool StartSession(const std::string& session_id,
                     const std::string& file_name,
                     size_t file_size,
                     const std::string& file_md5);
    
    /**
     * @brief 接收文件块（单个块）
     * @param session_id 会话 ID
     * @param chunk_index 块索引
     * @param data 块数据
     * @param size 块大小
     * @return 是否成功
     */
    bool ReceiveChunk(const std::string& session_id,
                     size_t chunk_index,
                     const unsigned char* data,
                     size_t size);
    
    /**
     * @brief 接收文件块批次（从共享内存批量读取）
     * @param session_id 会话 ID
     * @param batch_start_index 批次起始块索引
     * @param batch_count 本批次块数量
     * @return 是否成功
     */
    bool ReceiveBatch(const std::string& session_id,
                     size_t batch_start_index,
                     size_t batch_count);
    
    /**
     * @brief 检查传输是否完成（所有块都已接收）
     * @param session_id 会话 ID
     * @return 是否完成
     */
    bool IsTransferComplete(const std::string& session_id) const;
    
    /**
     * @brief 完成文件传输（校验并保存）
     * @param session_id 会话 ID
     * @return 是否成功
     */
    bool CompleteTransfer(const std::string& session_id);
    
    /**
     * @brief 取消传输
     * @param session_id 会话 ID
     */
    void CancelTransfer(const std::string& session_id);
    
    /**
     * @brief 获取传输进度
     * @param session_id 会话 ID
     * @return 进度百分比（0-100），如果会话不存在返回 -1
     */
    double GetProgress(const std::string& session_id) const;

private:
    std::string m_save_dir;                              ///< 文件保存目录
    std::string m_shm_name;                              ///< 共享内存名称
    size_t m_chunk_size;                                 ///< 块大小
    size_t m_batch_size;                                 ///< 每批传输的块数
    std::map<std::string, FileTransferSession> m_sessions;  ///< 会话映射（内存中，无持久化）
    SharedMemory m_shared_memory;                        ///< 共享内存对象
    
    /**
     * @brief 保存文件到磁盘
     * @param file_path 文件路径
     * @param data 文件数据
     * @param size 文件大小
     * @return 是否成功
     */
    bool SaveFile(const std::string& file_path,
                 const unsigned char* data,
                 size_t size);
};

}  // namespace fdbus
}  // namespace ipc
