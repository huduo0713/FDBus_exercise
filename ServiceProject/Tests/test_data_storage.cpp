#include <gtest/gtest.h>
#include "DataStorage.h"
#include "TestDataTypes.h"

/**
 * @brief 测试 DataStorage 的单例模式
 */
TEST(DataStorageTest, SingletonPattern) {
    DataStorage& instance1 = DataStorage::GetInstance();
    DataStorage& instance2 = DataStorage::GetInstance();
    
    // 验证两个引用指向同一个实例
    EXPECT_EQ(&instance1, &instance2);
}

/**
 * @brief 测试 Bool 类型数据的存储和获取
 */
TEST(DataStorageTest, BoolStorage) {
    DataStorage& storage = DataStorage::GetInstance();
    
    storage.SetBool(true);
    EXPECT_TRUE(storage.GetBool());
    
    storage.SetBool(false);
    EXPECT_FALSE(storage.GetBool());
}

/**
 * @brief 测试 Int 类型数据的存储和获取
 */
TEST(DataStorageTest, IntStorage) {
    DataStorage& storage = DataStorage::GetInstance();
    
    storage.SetInt(42);
    EXPECT_EQ(42, storage.GetInt());
    
    storage.SetInt(-100);
    EXPECT_EQ(-100, storage.GetInt());
    
    storage.SetInt(0);
    EXPECT_EQ(0, storage.GetInt());
}

/**
 * @brief 测试 Double 类型数据的存储和获取
 */
TEST(DataStorageTest, DoubleStorage) {
    DataStorage& storage = DataStorage::GetInstance();
    
    storage.SetDouble(3.14159);
    EXPECT_DOUBLE_EQ(3.14159, storage.GetDouble());
    
    storage.SetDouble(-273.15);
    EXPECT_DOUBLE_EQ(-273.15, storage.GetDouble());
    
    storage.SetDouble(0.0);
    EXPECT_DOUBLE_EQ(0.0, storage.GetDouble());
}

/**
 * @brief 测试 String 类型数据的存储和获取
 */
TEST(DataStorageTest, StringStorage) {
    DataStorage& storage = DataStorage::GetInstance();
    
    storage.SetString("Hello, World!");
    EXPECT_EQ("Hello, World!", storage.GetString());
    
    storage.SetString("");
    EXPECT_EQ("", storage.GetString());
    
    storage.SetString("中文测试");
    EXPECT_EQ("中文测试", storage.GetString());
}

/**
 * @brief 测试 TestInfo 结构体数据的存储和获取
 */
TEST(DataStorageTest, TestInfoStorage) {
    DataStorage& storage = DataStorage::GetInstance();
    
    TestInfo info;
    info.bool_param = true;
    info.int_param = 123;
    info.double_param = 45.67;
    info.string_param = "test string";
    
    storage.SetInfo(info);
    TestInfo retrieved = storage.GetInfo();
    
    EXPECT_EQ(info.bool_param, retrieved.bool_param);
    EXPECT_EQ(info.int_param, retrieved.int_param);
    EXPECT_DOUBLE_EQ(info.double_param, retrieved.double_param);
    EXPECT_EQ(info.string_param, retrieved.string_param);
}

/**
 * @brief 测试多次设置和获取的正确性
 */
TEST(DataStorageTest, MultipleOperations) {
    DataStorage& storage = DataStorage::GetInstance();
    
    // 设置所有类型的数据
    storage.SetBool(true);
    storage.SetInt(999);
    storage.SetDouble(1.234);
    storage.SetString("multiple test");
    
    TestInfo info;
    info.bool_param = false;
    info.int_param = -456;
    info.double_param = -7.89;
    info.string_param = "info test";
    storage.SetInfo(info);
    
    // 验证所有数据都正确存储
    EXPECT_TRUE(storage.GetBool());
    EXPECT_EQ(999, storage.GetInt());
    EXPECT_DOUBLE_EQ(1.234, storage.GetDouble());
    EXPECT_EQ("multiple test", storage.GetString());
    
    TestInfo retrieved = storage.GetInfo();
    EXPECT_EQ(false, retrieved.bool_param);
    EXPECT_EQ(-456, retrieved.int_param);
    EXPECT_DOUBLE_EQ(-7.89, retrieved.double_param);
    EXPECT_EQ("info test", retrieved.string_param);
}

// 测试主函数
int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
