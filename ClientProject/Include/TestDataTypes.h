#ifndef TEST_DATA_TYPES_H
#define TEST_DATA_TYPES_H

#include <string>

/**
 * @brief 测试数据结构
 * 包含多种数据类型的复合结构
 */
struct TestInfo {
    bool bool_param;
    int int_param;
    double double_param;
    std::string string_param;
    
    // 默认构造函数
    TestInfo() 
        : bool_param(false)
        , int_param(0)
        , double_param(0.0)
        , string_param("") {}
    
    // 带参数构造函数
    TestInfo(bool b, int i, double d, const std::string& s)
        : bool_param(b)
        , int_param(i)
        , double_param(d)
        , string_param(s) {}
};

#endif // TEST_DATA_TYPES_H
