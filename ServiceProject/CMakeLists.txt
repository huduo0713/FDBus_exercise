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

# 查找依赖库
find_package(glog REQUIRED)

# 源文件和目标的添加将在后续开发阶段完成
# TODO: 添加源文件
# TODO: 创建 server 可执行文件
# TODO: 创建 libtraining.so 动态库
# TODO: 链接 glog 库
