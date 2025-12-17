# ClientProject CMakeLists.txt
# 客户端工程构建配置

# CMake 最低版本要求
cmake_minimum_required(VERSION 3.10)

# 项目名称
project(ClientProject)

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
find_package(yaml-cpp REQUIRED)
find_package(OpenSSL REQUIRED)
# nlohmann-json 是 header-only 库，直接包含即可
include_directories(/usr/include/nlohmann)

# 收集源文件
file(GLOB CLIENT_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/LogUtil.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/TestClient.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/TestListenerImpl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/ClientMain.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/Config.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/SharedMemory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/MD5Util.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/TransferJournal.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/ProgressBar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/FileTransferClient.cpp
)

# 创建 client 可执行文件
add_executable(client ${CLIENT_SOURCES})
target_link_libraries(client
    fdbus
    glog::glog
    yaml-cpp
    OpenSSL::SSL
    OpenSSL::Crypto
    pthread
    rt  # for POSIX shared memory
)
