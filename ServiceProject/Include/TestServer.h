#ifndef TEST_SERVER_H
#define TEST_SERVER_H

#include <fdbus/common_defs.h>
#include <fdbus/CBaseServer.h>
#include <fdbus/CFdbSimpleSerializer.h>
#include "TestServiceImpl.h"
#include "FDBusProtocol.h"
#include "FileTransferHandler.h"
#include <memory>

using namespace ipc::fdbus;

/**
 * @brief TestServer - FDBus Server 封装类
 * 
 * 继承自 FDBus 的 CBaseServer，负责：
 * 1. 接收并处理客户端的方法调用（Set/Get 接口）
 * 2. 向所有订阅的客户端广播数据变更事件
 */
class TestServer : public CBaseServer {
public:
    /**
     * @brief 构造函数
     * @param name 服务名称
     * @param worker 工作线程（可选）
     */
    explicit TestServer(const char* name, CBaseWorker* worker = nullptr);
    
    /**
     * @brief 初始化文件传输处理器
     * @param save_dir 文件保存目录
     * @param shm_name 共享内存名称
     * @param chunk_size 块大小
     * @param batch_size 每批传输的块数
     * @param journal_file 传输日志文件
     */
    void InitFileTransferHandler(const std::string& save_dir,
                                 const std::string& shm_name,
                                 size_t chunk_size,
                                 size_t batch_size,
                                 const std::string& journal_file = "");
    
    /**
     * @brief 析构函数
     */
    ~TestServer() override;

protected:
    /**
     * @brief FDBus 回调：处理客户端的方法调用
     * @param msg_ref 消息对象
     */
    void onInvoke(CBaseJob::Ptr& msg_ref) override;
    
    /**
     * @brief FDBus 回调：客户端订阅事件
     * @param msg_ref 消息对象
     */
    void onSubscribe(CBaseJob::Ptr& msg_ref) override;

private:
    // ==================== 方法调用处理函数 ====================
    
    /**
     * @brief 处理 SetTestBool 方法调用
     */
    void HandleSetBool(CBaseJob::Ptr& msg_ref);
    
    /**
     * @brief 处理 SetTestInt 方法调用
     */
    void HandleSetInt(CBaseJob::Ptr& msg_ref);
    
    /**
     * @brief 处理 SetTestDouble 方法调用
     */
    void HandleSetDouble(CBaseJob::Ptr& msg_ref);
    
    /**
     * @brief 处理 SetTestString 方法调用
     */
    void HandleSetString(CBaseJob::Ptr& msg_ref);
    
    /**
     * @brief 处理 SetTestInfo 方法调用
     */
    void HandleSetInfo(CBaseJob::Ptr& msg_ref);
    
    /**
     * @brief 处理 GetTestBool 方法调用
     */
    void HandleGetBool(CBaseJob::Ptr& msg_ref);
    
    /**
     * @brief 处理 GetTestInt 方法调用
     */
    void HandleGetInt(CBaseJob::Ptr& msg_ref);
    
    /**
     * @brief 处理 GetTestDouble 方法调用
     */
    void HandleGetDouble(CBaseJob::Ptr& msg_ref);
    
    /**
     * @brief 处理 GetTestString 方法调用
     */
    void HandleGetString(CBaseJob::Ptr& msg_ref);
    
    /**
     * @brief 处理 GetTestInfo 方法调用
     */
    void HandleGetInfo(CBaseJob::Ptr& msg_ref);
    
    /**
     * @brief 处理 SendFile 方法调用
     */
    void HandleSendFile(CBaseJob::Ptr& msg_ref);
    
    // ==================== 广播函数 ====================
    
    /**
     * @brief 广播 Bool 值变更
     * @param value 新值
     */
    void BroadcastBoolChanged(bool value);
    
    /**
     * @brief 广播 Int 值变更
     * @param value 新值
     */
    void BroadcastIntChanged(int value);
    
    /**
     * @brief 广播 Double 值变更
     * @param value 新值
     */
    void BroadcastDoubleChanged(double value);
    
    /**
     * @brief 广播 String 值变更
     * @param value 新值
     */
    void BroadcastStringChanged(const std::string& value);
    
    /**
     * @brief 广播 TestInfo 值变更
     * @param value 新值
     */
    void BroadcastInfoChanged(const TestInfo& value);

private:
    TestServiceImpl m_service_impl;  ///< 业务逻辑实现
    std::unique_ptr<FileTransferHandler> m_file_handler;  ///< 文件传输处理器
    std::string m_shm_name;  ///< 共享内存名称
    size_t m_chunk_size;     ///< 块大小
};

#endif // TEST_SERVER_H
