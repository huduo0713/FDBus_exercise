#ifndef ITEST_LISTENER_H
#define ITEST_LISTENER_H

#include <string>
#include "TestDataTypes.h"

/**
 * @brief 测试监听器接口
 * Client 端需要实现此接口，用于接收 Server 的数据变更广播
 */
class ITestListener {
public:
    virtual ~ITestListener() = default;
    
    // 数据变更回调接口
    virtual void OnTestBoolChanged(bool param) = 0;
    virtual void OnTestIntChanged(int param) = 0;
    virtual void OnTestDoubleChanged(double param) = 0;
    virtual void OnTestStringChanged(const std::string& param) = 0;
    virtual void OnTestInfoChanged(const TestInfo& param) = 0;
};

#endif // ITEST_LISTENER_H
