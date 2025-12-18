#ifndef TEST_SERVICE_IMPL_H
#define TEST_SERVICE_IMPL_H

#include "ITestService.h"
#include "FileTransferHandler.h"
#include <functional>
#include <memory>

/**
 * @brief ITestService 接口的实现类
 * 
 * 负责处理业务逻辑：
 * 1. 接收 Set 请求，保存数据到 DataStorage
 * 2. 接收 Get 请求，从 DataStorage 读取数据
 * 3. 触发数据变更回调，用于 Server 广播
 */
class TestServiceImpl : public ITestService {
public:
    /**
     * @brief 数据变更回调函数类型
     */
    using BoolChangedCallback = std::function<void(bool)>;
    using IntChangedCallback = std::function<void(int)>;
    using DoubleChangedCallback = std::function<void(double)>;
    using StringChangedCallback = std::function<void(const std::string&)>;
    using InfoChangedCallback = std::function<void(const TestInfo&)>;
    
    TestServiceImpl();
    ~TestServiceImpl() override;
    
    // 实现 ITestService 接口
    bool SetTestBool(bool param) override;
    bool SetTestInt(int param) override;
    bool SetTestDouble(double param) override;
    bool SetTestString(const std::string& param) override;
    bool SetTestInfo(const TestInfo& param) override;
    
    bool GetTestBool() const override;
    int GetTestInt() const override;
    double GetTestDouble() const override;
    std::string GetTestString() const override;
    TestInfo GetTestInfo() const override;
    
    // 文件传输接口
    // 注意：file_buf 实际是 FileTransferMetadata 结构体指针
    // file_size 应该等于 sizeof(FileTransferMetadata)
    bool SendFile(unsigned char* file_buf, size_t file_size) override;
    
    /**
     * @brief 初始化文件传输处理器
     * @param save_dir 文件保存目录
     * @param shm_name 共享内存名称
     * @param chunk_size 块大小（默认 1KB）
     * @param batch_size 每批传输的块数（默认 10240）
     */
    void InitFileTransferHandler(const std::string& save_dir,
                                 const std::string& shm_name,
                                 size_t chunk_size = 1024,
                                 size_t batch_size = 10240);
    
    // 注册数据变更回调（用于广播）
    void RegisterBoolChangedCallback(BoolChangedCallback callback);
    void RegisterIntChangedCallback(IntChangedCallback callback);
    void RegisterDoubleChangedCallback(DoubleChangedCallback callback);
    void RegisterStringChangedCallback(StringChangedCallback callback);
    void RegisterInfoChangedCallback(InfoChangedCallback callback);
    
private:
    // 数据变更回调
    BoolChangedCallback m_bool_changed_callback;
    IntChangedCallback m_int_changed_callback;
    DoubleChangedCallback m_double_changed_callback;
    StringChangedCallback m_string_changed_callback;
    InfoChangedCallback m_info_changed_callback;
    
    // 文件传输处理器
    std::unique_ptr<ipc::fdbus::FileTransferHandler> m_file_handler;
};

#endif // TEST_SERVICE_IMPL_H
