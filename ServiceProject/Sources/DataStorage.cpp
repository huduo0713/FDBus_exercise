#include "DataStorage.h"
#include <glog/logging.h>

DataStorage& DataStorage::GetInstance() {
    static DataStorage instance;
    return instance;
}

void DataStorage::SetBool(bool value) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_bool_value = value;
    m_info_value.bool_param = value;  // 同步到 TestInfo
    LOG(INFO) << "[DataStorage] Bool 设置为: " << (value ? "true" : "false");
}

void DataStorage::SetInt(int value) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_int_value = value;
    m_info_value.int_param = value;  // 同步到 TestInfo
    LOG(INFO) << "[DataStorage] Int 设置为: " << value;
}

void DataStorage::SetDouble(double value) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_double_value = value;
    m_info_value.double_param = value;  // 同步到 TestInfo
    LOG(INFO) << "[DataStorage] Double 设置为: " << value;
}

void DataStorage::SetString(const std::string& value) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_string_value = value;
    m_info_value.string_param = value;  // 同步到 TestInfo
    LOG(INFO) << "[DataStorage] String 设置为: \"" << value << "\"";
}

void DataStorage::SetInfo(const TestInfo& value) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_info_value = value;
    LOG(INFO) << "[DataStorage] TestInfo 设置为: {bool=" << (value.bool_param ? "true" : "false")
              << ", int=" << value.int_param
              << ", double=" << value.double_param
              << ", string=\"" << value.string_param << "\"}";
}

bool DataStorage::GetBool() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_bool_value;
}

int DataStorage::GetInt() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_int_value;
}

double DataStorage::GetDouble() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_double_value;
}

std::string DataStorage::GetString() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_string_value;
}

TestInfo DataStorage::GetInfo() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_info_value;
}
