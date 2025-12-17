#pragma once

#include <string>
#include <cstddef>
#include <vector>
#include <ctime>

namespace ipc {
namespace fdbus {

/**
 * @brief 传输状态枚举
 */
enum class TransferStatus {
    PENDING,      ///< 等待开始
    IN_PROGRESS,  ///< 传输中
    PAUSED,       ///< 暂停
    COMPLETED,    ///< 完成
    FAILED        ///< 失败
};

/**
 * @brief 单个文件的传输记录
 */
struct FileTransferRecord {
    std::string session_id;           ///< 会话ID（唯一标识一次传输）
    std::string file_path;            ///< 源文件路径
    std::string file_name;            ///< 文件名
    std::string file_md5;             ///< 文件 MD5
    size_t file_size;                 ///< 文件大小（字节）
    size_t total_chunks;              ///< 总块数
    size_t completed_chunks;          ///< 已完成块数
    std::vector<bool> chunk_status;   ///< 每个块的完成状态
    TransferStatus status;            ///< 传输状态
    std::time_t start_time;           ///< 开始时间
    std::time_t last_update_time;     ///< 最后更新时间
    std::string error_message;        ///< 错误信息（如果失败）
    
    FileTransferRecord()
        : file_size(0)
        , total_chunks(0)
        , completed_chunks(0)
        , status(TransferStatus::PENDING)
        , start_time(0)
        , last_update_time(0) {
    }
};

/**
 * @brief 传输日志管理类
 * 
 * 使用 JSON 格式持久化传输状态，支持断点续传
 */
class TransferJournal {
public:
    /**
     * @brief 构造函数
     * @param journal_file 日志文件路径
     */
    explicit TransferJournal(const std::string& journal_file);
    
    /**
     * @brief 析构函数
     */
    ~TransferJournal();
    
    /**
     * @brief 加载日志文件
     * @return 是否加载成功
     */
    bool Load();
    
    /**
     * @brief 保存日志文件
     * @return 是否保存成功
     */
    bool Save();
    
    /**
     * @brief 添加新的传输记录
     * @param record 传输记录
     * @return 是否添加成功
     */
    bool AddRecord(const FileTransferRecord& record);
    
    /**
     * @brief 更新传输记录
     * @param session_id 会话 ID
     * @param record 传输记录
     * @return 是否更新成功
     */
    bool UpdateRecord(const std::string& session_id, const FileTransferRecord& record);
    
    /**
     * @brief 获取传输记录
     * @param session_id 会话 ID
     * @param record 输出参数：传输记录
     * @return 是否找到记录
     */
    bool GetRecord(const std::string& session_id, FileTransferRecord& record) const;
    
    /**
     * @brief 删除传输记录
     * @param session_id 会话 ID
     * @return 是否删除成功
     */
    bool DeleteRecord(const std::string& session_id);
    
    /**
     * @brief 获取所有未完成的传输记录
     * @return 未完成的传输记录列表
     */
    std::vector<FileTransferRecord> GetIncompleteRecords() const;
    
    /**
     * @brief 清理所有已完成的传输记录
     * @return 清理的记录数量
     */
    size_t CleanupCompletedRecords();
    
    /**
     * @brief 清理所有记录
     */
    void Clear();
    
    /**
     * @brief 生成唯一的会话 ID
     * @return 会话 ID
     */
    static std::string GenerateSessionId();
    
    /**
     * @brief 标记为有未保存的更改
     */
    void SetDirty();
    
    /**
     * @brief 强制保存（用于异常退出时的atexit回调）
     */
    void ForceSave();

private:
    std::string m_journal_file;                           ///< 日志文件路径
    std::vector<FileTransferRecord> m_records;            ///< 传输记录列表
    bool m_dirty;                                         ///< 是否有未保存的更改
    
    /**
     * @brief 将 TransferStatus 转换为字符串
     */
    static std::string StatusToString(TransferStatus status);
    
    /**
     * @brief 将字符串转换为 TransferStatus
     */
    static TransferStatus StringToStatus(const std::string& str);
};

}  // namespace fdbus
}  // namespace ipc
