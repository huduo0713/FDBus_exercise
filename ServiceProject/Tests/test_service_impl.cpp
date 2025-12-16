#include <gtest/gtest.h>
#include "TestServiceImpl.h"
#include "DataStorage.h"

/**
 * @brief 测试 TestServiceImpl 的 Set 接口
 */
class TestServiceImplTest : public ::testing::Test {
protected:
    void SetUp() override {
        service_impl = new TestServiceImpl();
    }
    
    void TearDown() override {
        delete service_impl;
    }
    
    TestServiceImpl* service_impl;
};

TEST_F(TestServiceImplTest, SetAndGetBool) {
    EXPECT_TRUE(service_impl->SetTestBool(true));
    EXPECT_TRUE(service_impl->GetTestBool());
    
    EXPECT_TRUE(service_impl->SetTestBool(false));
    EXPECT_FALSE(service_impl->GetTestBool());
}

TEST_F(TestServiceImplTest, SetAndGetInt) {
    EXPECT_TRUE(service_impl->SetTestInt(42));
    EXPECT_EQ(42, service_impl->GetTestInt());
    
    EXPECT_TRUE(service_impl->SetTestInt(-100));
    EXPECT_EQ(-100, service_impl->GetTestInt());
}

TEST_F(TestServiceImplTest, SetAndGetDouble) {
    EXPECT_TRUE(service_impl->SetTestDouble(3.14));
    EXPECT_DOUBLE_EQ(3.14, service_impl->GetTestDouble());
    
    EXPECT_TRUE(service_impl->SetTestDouble(-273.15));
    EXPECT_DOUBLE_EQ(-273.15, service_impl->GetTestDouble());
}

TEST_F(TestServiceImplTest, SetAndGetString) {
    EXPECT_TRUE(service_impl->SetTestString("Hello"));
    EXPECT_EQ("Hello", service_impl->GetTestString());
    
    EXPECT_TRUE(service_impl->SetTestString(""));
    EXPECT_EQ("", service_impl->GetTestString());
}

TEST_F(TestServiceImplTest, SetAndGetTestInfo) {
    TestInfo info;
    info.bool_param = true;
    info.int_param = 123;
    info.double_param = 45.67;
    info.string_param = "test";
    
    EXPECT_TRUE(service_impl->SetTestInfo(info));
    
    TestInfo retrieved = service_impl->GetTestInfo();
    EXPECT_EQ(info.bool_param, retrieved.bool_param);
    EXPECT_EQ(info.int_param, retrieved.int_param);
    EXPECT_DOUBLE_EQ(info.double_param, retrieved.double_param);
    EXPECT_EQ(info.string_param, retrieved.string_param);
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
