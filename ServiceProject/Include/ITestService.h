#ifndef ITEST_SERVICE_H
#define ITEST_SERVICE_H

#include <string>
#include <cstring>
#include "TestDataTypes.h"

/**
 * @brief 文件传输元数据结构
 * 用于在 SendFile 接口中通过 file_buf 传递参数
 */
struct FileTransferMetadata {
    char session_id[64];        // 会话ID
    char file_name[256];        // 文件名
    char file_md5[33];          // MD5 (32字符 + '\0')
    size_t file_size;           // 文件大小
    size_t total_chunks;        // 总块数
    size_t batch_start_index;   // 批次起始索引
    size_t batch_count;         // 批次块数
    
    // 构造函数
    FileTransferMetadata() 
        : file_size(0), total_chunks(0), batch_start_index(0), batch_count(0) {
        std::memset(session_id, 0, sizeof(session_id));
        std::memset(file_name, 0, sizeof(file_name));
        std::memset(file_md5, 0, sizeof(file_md5));
    }
    
    // 设置字符串字段（带长度检查）
    void SetSessionId(const std::string& id) {
        std::strncpy(session_id, id.c_str(), sizeof(session_id) - 1);
    }
    void SetFileName(const std::string& name) {
        std::strncpy(file_name, name.c_str(), sizeof(file_name) - 1);
    }
    void SetFileMd5(const std::string& md5) {
        std::strncpy(file_md5, md5.c_str(), sizeof(file_md5) - 1);
    }
};

/**
 * @brief 测试服务接口
 * Service 端需要实现此接口，提供数据的存储和查询功能
 */
class ITestService {
public:
    virtual ~ITestService() = default;
    
    // Set 接口 - 设置各类型数据
    virtual bool SetTestBool(bool param) = 0;
    virtual bool SetTestInt(int param) = 0;
    virtual bool SetTestDouble(double param) = 0;
    virtual bool SetTestString(const std::string& param) = 0;
    virtual bool SetTestInfo(const TestInfo& param) = 0;
    
    // Get 接口 - 获取各类型数据
    virtual bool GetTestBool() const = 0;
    virtual int GetTestInt() const = 0;
    virtual double GetTestDouble() const = 0;
    virtual std::string GetTestString() const = 0;
    virtual TestInfo GetTestInfo() const = 0;
    
    // 文件传输接口
    virtual bool SendFile(unsigned char* file_buf, size_t file_size) = 0;
};

#endif // ITEST_SERVICE_H
