# ServiceProject CMakeLists.txt
# 服务端工程构建配置

# CMake 最低版本要求
cmake_minimum_required(VERSION 3.10)

# 项目名称
project(ServiceProject)

# C++ 标准设置
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 编译模式相关设置
# Debug 模式：包含调试符号
# Release 模式：优化并去除符号
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

# 包含目录
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/Include)

# FDBus 库配置
set(FDBUS_ROOT "/home/linux/software/fdbus")
set(FDBUS_INCLUDE_DIR "${FDBUS_ROOT}/public")
set(FDBUS_LIB_DIR "${FDBUS_ROOT}/build")

include_directories(${FDBUS_INCLUDE_DIR})
link_directories(${FDBUS_LIB_DIR})

# 查找依赖库
find_package(glog REQUIRED)

# 收集源文件
file(GLOB SERVICE_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/DataStorage.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/TestServiceImpl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/LogUtil.cpp
)

# 创建 libtraining.so 动态库
add_library(training SHARED ${SERVICE_SOURCES})
target_link_libraries(training
    fdbus
    glog::glog
    pthread
)

# TODO: 创建 server 可执行文件（添加 ServerMain.cpp 后）
