#ifndef TEST_CLIENT_H
#define TEST_CLIENT_H

#include <fdbus/common_defs.h>
#include <fdbus/CBaseClient.h>
#include <fdbus/CFdbSimpleSerializer.h>
#include "ITestService.h"
#include "ITestListener.h"
#include "FDBusProtocol.h"
#include "TestDataTypes.h"
#include "FileTransferClient.h"
#include <memory>

using namespace ipc::fdbus;

/**
 * @brief TestClient - FDBus Client 封装类
 * 
 * 继承自 FDBus 的 CBaseClient 和 ITestService 接口，负责：
 * 1. 实现 ITestService 接口（通过 FDBus IPC 调用服务端）
 * 2. 连接到服务端并调用远程方法（Set/Get 接口）
 * 3. 订阅服务端广播事件
 * 4. 接收广播并回调 ITestListener
 */
class TestClient : public CBaseClient, public ITestService {
public:
    /**
     * @brief 构造函数
     * @param name 客户端名称
     * @param worker 工作线程（可选）
     */
    explicit TestClient(const char* name, CBaseWorker* worker = nullptr);
    
    /**
     * @brief 析构函数
     */
    virtual ~TestClient();
    
    /**
     * @brief 设置事件监听器
     * @param listener 监听器对象（用于接收广播事件）
     */
    void SetListener(ITestListener* listener);
    
    // ==================== ITestService 接口实现（通过 IPC 调用） ====================
    
    /**
     * @brief 调用服务端 SetTestBool
     * @param param 布尔值
     * @return 是否调用成功
     */
    bool SetTestBool(bool param) override;
    
    /**
     * @brief 调用服务端 SetTestInt
     * @param param 整数值
     * @return 是否调用成功
     */
    bool SetTestInt(int param) override;
    
    /**
     * @brief 调用服务端 SetTestDouble
     * @param param 浮点数值
     * @return 是否调用成功
     */
    bool SetTestDouble(double param) override;
    
    /**
     * @brief 调用服务端 SetTestString
     * @param param 字符串值
     * @return 是否调用成功
     */
    bool SetTestString(const std::string& param) override;
    
    /**
     * @brief 调用服务端 SetTestInfo
     * @param param TestInfo 结构体
     * @return 是否调用成功
     */
    bool SetTestInfo(const TestInfo& param) override;
    
    /**
     * @brief 调用服务端 GetTestBool
     * @return 布尔值
     */
    bool GetTestBool() const override;
    
    /**
     * @brief 调用服务端 GetTestInt
     * @return 整数值
     */
    int GetTestInt() const override;
    
    /**
     * @brief 调用服务端 GetTestDouble
     * @return 浮点数值
     */
    double GetTestDouble() const override;
    
    /**
     * @brief 调用服务端 GetTestString
     * @return 字符串值
     */
    std::string GetTestString() const override;
    
    /**
     * @brief 调用服务端 GetTestInfo
     * @return TestInfo 结构体
     */
    TestInfo GetTestInfo() const override;
    
    /**
     * @brief 发送文件（ITestService 接口实现）
     * @param file_buf 文件路径字符串指针（可通过 reinterpret_cast 传递）
     * @param file_size 文件路径长度
     * @return 是否发送成功
     * 
     * 使用示例：
     *   std::string path = "/path/to/file";
     *   client.SendFile(reinterpret_cast<unsigned char*>(const_cast<char*>(path.c_str())), path.size());
     */
    bool SendFile(unsigned char* file_buf, size_t file_size) override;
    
    /**
     * @brief 发送文件元数据到服务端（内部接口，由 FileTransferClient 调用）
     * @param metadata_buf 序列化的元数据缓冲区
     * @param metadata_size 缓冲区大小
     * @return 是否发送成功
     */
    bool SendFileMetadata(unsigned char* metadata_buf, size_t metadata_size);
    
    /**
     * @brief 获取未完成的文件传输记录
     * @return 未完成的传输记录列表
     */
    std::vector<FileTransferRecord> GetIncompleteTransfers();
    
    /**
     * @brief 恢复指定的文件传输
     * @param session_id 会话ID
     * @return 是否成功恢复
     */
    bool ResumeTransfer(const std::string& session_id);
    
    /**
     * @brief 订阅所有事件
     */
    void SubscribeEvents();

protected:
    /**
     * @brief 处理服务端广播事件
     * @param msg_ref 消息引用
     */
    void onBroadcast(CBaseJob::Ptr& msg_ref) override;
    
    /**
     * @brief 连接成功回调
     * @param info 连接信息（包含会话ID和是否首次连接）
     */
    void onOnline(const CFdbOnlineInfo &info) override;
    
    /**
     * @brief 连接断开回调
     * @param info 连接信息（包含会话ID和是否最后一个会话）
     */
    void onOffline(const CFdbOnlineInfo &info) override;

private:
    ITestListener* m_listener;  ///< 事件监听器
    std::unique_ptr<FileTransferClient> m_file_transfer_client;  ///< 文件传输客户端（内部组件）
    
    /**
     * @brief 同步调用服务端方法
     * @param method_id 方法 ID
     * @param serializer 序列化的参数
     * @param[out] reply_data 回复数据
     * @return 是否调用成功
     */
    bool InvokeSync(FdbMsgCode_t method_id, 
                   CFdbSimpleSerializer& serializer,
                   CFdbSimpleDeserializer& reply_data);
    
    // FileTransferClient 需要访问 SendFileInternal
    friend class FileTransferClient;
};

#endif // TEST_CLIENT_H
