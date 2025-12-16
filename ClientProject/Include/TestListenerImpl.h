#ifndef TEST_LISTENER_IMPL_H
#define TEST_LISTENER_IMPL_H

#include "ITestListener.h"
#include <iostream>

/**
 * @brief TestListenerImpl - ITestListener 接口实现
 * 
 * 接收服务端的数据变更广播，打印到控制台
 */
class TestListenerImpl : public ITestListener {
public:
    /**
     * @brief Bool 值变更通知
     * @param param 新的 Bool 值
     */
    void OnTestBoolChanged(bool param) override;
    
    /**
     * @brief Int 值变更通知
     * @param param 新的 Int 值
     */
    void OnTestIntChanged(int param) override;
    
    /**
     * @brief Double 值变更通知
     * @param param 新的 Double 值
     */
    void OnTestDoubleChanged(double param) override;
    
    /**
     * @brief String 值变更通知
     * @param param 新的 String 值
     */
    void OnTestStringChanged(const std::string& param) override;
    
    /**
     * @brief TestInfo 变更通知
     * @param param 新的 TestInfo 值
     */
    void OnTestInfoChanged(const TestInfo& param) override;
};

#endif // TEST_LISTENER_IMPL_H
