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
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

message(STATUS "========================================")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

# Debug 模式：调试符号 + 无优化 + 更多警告
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall -Wno-unused-parameter")
    message(STATUS "Debug flags: ${CMAKE_CXX_FLAGS_DEBUG}")
    message(STATUS "Debuggable: YES (use gdb for debugging)")
endif()

# Release 模式：高度优化 + 去除符号 + NDEBUG
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
    message(STATUS "Release flags: ${CMAKE_CXX_FLAGS_RELEASE}")
    message(STATUS "Optimized: YES (stripped symbols)")
    # Release模式自动strip符号
    set(CMAKE_STRIP strip)
endif()

message(STATUS "========================================")

# 包含目录
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/Include)

# ServiceProject 库配置（链接 libtraining.so）
set(SERVICE_PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../ServiceProject")
set(SERVICE_INCLUDE_DIR "${SERVICE_PROJECT_ROOT}/Include")
string(TOLOWER ${CMAKE_BUILD_TYPE} CMAKE_BUILD_TYPE_LOWER)
set(SERVICE_LIB_DIR "${SERVICE_PROJECT_ROOT}/build-${CMAKE_BUILD_TYPE_LOWER}")

include_directories(${SERVICE_INCLUDE_DIR})
link_directories(${SERVICE_LIB_DIR})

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

# 收集源文件（LogUtil、MD5Util、SharedMemory 从 libtraining.so 获取）
file(GLOB CLIENT_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/TestClient.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/TestListenerImpl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/ClientMain.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/Config.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/TransferJournal.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/ProgressBar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources/FileTransferClient.cpp
)

# 创建 client 可执行文件
add_executable(client ${CLIENT_SOURCES})
target_link_libraries(client
    training  # ServiceProject 生成的动态库
    fdbus
    glog::glog
    yaml-cpp
    OpenSSL::SSL
    OpenSSL::Crypto
    pthread
    rt  # for POSIX shared memory
)
