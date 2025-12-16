#ifndef DATA_STORAGE_H
#define DATA_STORAGE_H

#include "TestDataTypes.h"
#include <string>
#include <mutex>

/**
 * @brief 线程安全的数据存储单例类
 * 用于保存所有通过 Set 接口设置的数据
 */
class DataStorage {
public:
    /**
     * @brief 获取单例实例
     * @return DataStorage& 单例引用
     */
    static DataStorage& GetInstance();

    // Set 接口
    void SetBool(bool value);
    void SetInt(int value);
    void SetDouble(double value);
    void SetString(const std::string& value);
    void SetInfo(const TestInfo& value);

    // Get 接口
    bool GetBool() const;
    int GetInt() const;
    double GetDouble() const;
    std::string GetString() const;
    TestInfo GetInfo() const;

private:
    // 私有构造函数，防止外部创建实例
    DataStorage() = default;
    ~DataStorage() = default;

    // 禁止拷贝和赋值
    DataStorage(const DataStorage&) = delete;
    DataStorage& operator=(const DataStorage&) = delete;

    // 存储的数据
    bool m_bool_value = false;
    int m_int_value = 0;
    double m_double_value = 0.0;
    std::string m_string_value;
    TestInfo m_info_value;

    // 线程安全保护
    mutable std::mutex m_mutex;
};

#endif // DATA_STORAGE_H
