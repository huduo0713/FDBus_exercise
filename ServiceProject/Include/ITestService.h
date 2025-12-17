#ifndef ITEST_SERVICE_H
#define ITEST_SERVICE_H

#include <string>
#include "TestDataTypes.h"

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
