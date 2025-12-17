#ifndef TEST_CLIENT_H
#define TEST_CLIENT_H

#include <fdbus/common_defs.h>
#include <fdbus/CBaseClient.h>
#include <fdbus/CFdbSimpleSerializer.h>
#include "ITestService.h"
#include "ITestListener.h"
#include "FDBusProtocol.h"
#include "TestDataTypes.h"

using namespace ipc::fdbus;

/**
 * @brief TestClient - FDBus Client 封装类
 * 
 * 继承自 FDBus 的 CBaseClient，负责：
 * 1. 连接到服务端并调用远程方法（Set/Get 接口）
 * 2. 订阅服务端广播事件
 * 3. 接收广播并回调 ITestListener
 */
class TestClient : public CBaseClient {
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
    bool SetTestBool(bool param);
    
    /**
     * @brief 调用服务端 SetTestInt
     * @param param 整数值
     * @return 是否调用成功
     */
    bool SetTestInt(int param);
    
    /**
     * @brief 调用服务端 SetTestDouble
     * @param param 浮点数值
     * @return 是否调用成功
     */
    bool SetTestDouble(double param);
    
    /**
     * @brief 调用服务端 SetTestString
     * @param param 字符串值
     * @return 是否调用成功
     */
    bool SetTestString(const std::string& param);
    
    /**
     * @brief 调用服务端 SetTestInfo
     * @param param TestInfo 结构体
     * @return 是否调用成功
     */
    bool SetTestInfo(const TestInfo& param);
    
    /**
     * @brief 调用服务端 GetTestBool
     * @param[out] result 返回的布尔值
     * @return 是否调用成功
     */
    bool GetTestBool(bool& result);
    
    /**
     * @brief 调用服务端 GetTestInt
     * @param[out] result 返回的整数值
     * @return 是否调用成功
     */
    bool GetTestInt(int& result);
    
    /**
     * @brief 调用服务端 GetTestDouble
     * @param[out] result 返回的浮点数值
     * @return 是否调用成功
     */
    bool GetTestDouble(double& result);
    
    /**
     * @brief 调用服务端 GetTestString
     * @param[out] result 返回的字符串值
     * @return 是否调用成功
     */
    bool GetTestString(std::string& result);
    
    /**
     * @brief 调用服务端 GetTestInfo
     * @param[out] result 返回的 TestInfo 结构体
     * @return 是否调用成功
     */
    bool GetTestInfo(TestInfo& result);
    
    /**
     * @brief 调用服务端 SendFile（发送文件数据）
     * @param file_buf 文件缓冲区
     * @param file_size 文件大小
     * @return 是否调用成功
     */
    bool SendFile(unsigned char* file_buf, size_t file_size);
    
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
};

#endif // TEST_CLIENT_H
