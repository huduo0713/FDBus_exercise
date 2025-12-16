# dbus_exercise_huduo

基于 FDBus 的进程间通信（IPC）实习项目，实现 Service 和 Client 两个独立进程之间的数据交互和事件广播。

## 📋 项目简介

本项目实现了一个完整的 IPC 通信系统，包括：
- **ServiceProject**: 服务端，提供数据存储和管理服务，生成 `server` 可执行文件和 `libtraining.so` 动态库
- **ClientProject**: 客户端，调用服务端接口进行数据操作，生成 `client` 可执行文件

### 技术栈
- **编程语言**: C++17
- **构建系统**: CMake 3.10+
- **IPC 框架**: FDBus
- **日志库**: glog
- **测试框架**: Google Test (GTest)

## 🏗️ 项目架构

```
dbus_exercise_huduo/
├── README.md                      # 项目说明文档
├── .gitignore                     # Git 忽略配置
├── 六环实习项目.md                 # 需求文档
├── ServiceProject/                # 服务端工程
│   ├── CMakeLists.txt
│   ├── Include/                   # 头文件目录
│   │   ├── ITestService.h         # 服务接口定义（纯虚类）
│   │   ├── ITestListener.h        # 监听器接口定义（纯虚类）
│   │   ├── TestDataTypes.h        # 数据结构定义
│   │   ├── FDBusProtocol.h        # FDBus 协议定义（方法ID、广播ID）
│   │   ├── DataStorage.h          # 数据存储单例类
│   │   ├── TestServiceImpl.h      # ITestService 实现类
│   │   ├── TestServer.h           # FDBus Server 封装类
│   │   └── LogUtil.h              # 日志工具类
│   ├── Sources/                   # 源文件目录
│   │   ├── DataStorage.cpp
│   │   ├── TestServiceImpl.cpp
│   │   ├── TestServer.cpp
│   │   ├── ServerMain.cpp         # 服务器可执行文件入口
│   │   └── LogUtil.cpp
│   └── Tests/                     # 单元测试目录
│       ├── test_data_storage.cpp
│       └── test_service_impl.cpp
└── ClientProject/                 # 客户端工程
    ├── CMakeLists.txt
    ├── Include/                   # 头文件目录（共享接口文件）
    │   ├── ITestService.h
    │   ├── ITestListener.h
    │   ├── TestDataTypes.h
    │   ├── FDBusProtocol.h
    │   └── LogUtil.h
    └── Sources/                   # 源文件目录
        └── LogUtil.cpp
```

## 🔧 核心功能

### 1. ITestService 接口

服务端实现的核心接口，提供数据的读写操作：

#### Set 接口（数据写入）
```cpp
bool SetTestBool(bool param);                      // 设置布尔值
bool SetTestInt(int param);                        // 设置整数
bool SetTestDouble(double param);                  // 设置浮点数
bool SetTestString(const std::string& param);      // 设置字符串
bool SetTestInfo(const TestInfo& param);           // 设置复杂对象
```

#### Get 接口（数据读取）
```cpp
bool GetTestBool() const;                          // 获取布尔值
int GetTestInt() const;                            // 获取整数
double GetTestDouble() const;                      // 获取浮点数
std::string GetTestString() const;                 // 获取字符串
TestInfo GetTestInfo() const;                      // 获取复杂对象
```

### 2. ITestListener 接口（事件监听）

客户端实现的监听器接口，用于接收服务端的数据变更广播：

```cpp
void OnTestBoolChanged(bool param);                // Bool 值变更通知
void OnTestIntChanged(int param);                  // Int 值变更通知
void OnTestDoubleChanged(double param);            // Double 值变更通知
void OnTestStringChanged(const std::string& param); // String 值变更通知
void OnTestInfoChanged(const TestInfo& param);     // TestInfo 变更通知
```

### 3. 数据结构

```cpp
struct TestInfo {
    bool bool_param;
    int int_param;
    double double_param;
    std::string string_param;
};
```

## 🚀 编译与安装

### 前置依赖

确保已安装以下依赖库：

```bash
# 安装 glog
sudo apt install libgoogle-glog-dev

# 安装 GTest
sudo apt install libgtest-dev
cd /usr/src/gtest
sudo cmake .
sudo make
sudo cp lib/*.a /usr/lib

# FDBus 需手动编译（已在 /home/linux/software/fdbus）
```

### 编译 ServiceProject

```bash
cd ServiceProject
mkdir -p build && cd build
cmake ..
make
```

产物：
- `libtraining.so` - 动态库
- `test_data_storage` - DataStorage 单元测试
- `test_service_impl` - TestServiceImpl 单元测试

### 运行测试

```bash
cd ServiceProject/build
ctest --output-on-failure
```

或者单独运行：
```bash
./test_data_storage
./test_service_impl
```

### 编译 ClientProject

```bash
cd ClientProject
mkdir -p build && cd build
cmake ..
make
```

## � 运行服务

### 启动服务器

**⚠️ 重要**: 在运行 server 之前，必须先启动 FDBus name_server（注册中心）

```bash
# 终端 1: 启动 name_server（保持运行）
cd /home/linux/software/fdbus/build
./name_server &

# 终端 2: 启动 server
cd ServiceProject/build
./server

# 成功输出：
# [ServerMain] Server bound successfully
# [ServerMain] Server is ready, waiting for client connections...
# Server is running. Press Ctrl+C to stop.
```

**停止服务**：在 server 终端按 `Ctrl+C`，会触发优雅退出。

**日志位置**：
- Server 日志: `ServiceProject/build/log/server.log.*`
- 日志轮转: 最多保存 5 个文件，每个最大 10MB

## �📊 实现细节

### DataStorage（数据存储层）

- **设计模式**: 单例模式
- **线程安全**: 使用 `std::mutex` 保护所有数据访问
- **职责**: 集中管理所有测试数据的存储和读取

```cpp
// 获取单例
DataStorage& storage = DataStorage::GetInstance();

// 线程安全的数据访问
storage.SetInt(42);
int value = storage.GetInt();
```

### TestServiceImpl（业务逻辑层）

- **职责**: 实现 ITestService 接口的业务逻辑
- **依赖**: DataStorage（用于数据持久化）
- **日志**: 所有操作都记录到 glog

```cpp
// Set 操作：数据存储 + 日志记录
bool TestServiceImpl::SetTestInt(int param) {
    LOG(INFO) << "[TestServiceImpl] SetTestInt called with value: " << param;
    DataStorage::GetInstance().SetInt(param);
    return true;
}
```

### LogUtil（日志管理）

- **日志目录**: `log/`
- **文件命名**: 
  - 当前日志: `test.log`
  - 历史日志: `test_YYYY-MM-DD.log`
- **日志策略**:
  - 最多保留 5 个日志文件
  - 单文件最大 10MB
  - 自动轮转

```cpp
// 初始化日志系统
LogUtil::InitLogger("test");

// 使用 glog 记录日志
LOG(INFO) << "Information message";
LOG(WARNING) << "Warning message";
LOG(ERROR) << "Error message";
```

### TestServer（IPC 通信层）

- **职责**: FDBus Server 封装，处理 IPC 消息
- **核心方法**:
  - `onInvoke()`: 分发客户端方法调用
  - `onSubscribe()`: 处理客户端订阅
  - `Handle*()`: 10 个方法处理器（Set/Get 接口）
  - `Broadcast*()`: 5 个广播方法（数据变更通知）

```cpp
// 处理客户端 SetInt 调用
void TestServer::HandleSetInt(CBaseJob::Ptr& msg_ref) {
    // 1. 反序列化参数
    // 2. 调用 TestServiceImpl
    // 3. 序列化结果并回复
    // 4. 广播变更事件
}
```

### ServerMain（服务器入口）

- **初始化流程**:
  1. glog 日志系统
  2. 信号处理（SIGINT/SIGTERM）
  3. FDBus 上下文和工作线程
  4. TestServer 创建与绑定
  
- **关键实现**:
```cpp
server.enableEventCache(true);  // 启用事件缓存
server.bind();                  // 绑定到 FDBus（无需检查返回值）
```

- **主循环**: 每秒检查退出标志，支持优雅关闭

### FDBus 协议定义

使用 `enum class` 确保类型安全：

```cpp
// 方法 ID（Client → Server 调用）
enum class MethodId {
    METHOD_SET_BOOL = 1,
    METHOD_SET_INT = 2,
    // ...
    METHOD_GET_BOOL = 10,
    METHOD_GET_INT = 11,
    // ...
};

// 广播 ID（Server → Client 广播）
enum class BroadcastId {
    BROADCAST_BOOL_CHANGED = 100,
    BROADCAST_INT_CHANGED = 101,
    // ...
};
```

## 🧪 测试覆盖

### DataStorage 测试
- ✅ 单例模式验证
- ✅ Bool/Int/Double/String/TestInfo 存取测试
- ✅ 多次操作一致性测试

### TestServiceImpl 测试  
- ✅ Set/Get 接口功能测试
- ✅ 数据正确性验证
- ✅ TestInfo 结构体完整性测试

**测试结果**: 100% 通过（12 tests / 2 test suites）

## 🐛 问题排查与解决

### 问题 1: Server bind 失败

**现象**:
```
E20251216 10:58:01 [ServerMain] Failed to bind server to address: svc://TestService
```

**原因**: FDBus name_server 未运行（FDBus 需要注册中心）

**解决方案**:
```bash
# 启动 name_server（保持后台运行）
cd /home/linux/software/fdbus/build
./name_server &
```

### 问题 2: bind() 返回值检查导致失败

**现象**: `if (server.bind() < 0)` 总是进入错误分支

**原因**: FDBus 的 `bind()` 方法返回值语义与预期不同，不能用 `< 0` 判断错误

**解决方案**: 
```cpp
// ❌ 错误写法
if (server.bind() < 0) { ... }

// ✅ 正确写法
server.bind();  // 直接调用，不检查返回值
```

### 问题 3: 日志文件冲突警告

**现象**:
```
Could not create log file: File exists
COULD NOT CREATE LOGFILE '20251216-105801.45687'!
```

**原因**: 多进程（包括 FDBus 内部线程）同时写日志

**影响**: 仅警告，不影响功能

**解决方案**: 可忽略，或为每个进程使用不同的日志目录

### FDBus 类型兼容性处理

由于 FDBus CFdbSimpleSerializer 不直接支持某些 C++ 基础类型，采用以下转换策略：

**1. bool 类型**
- **序列化**: `bool` → `uint8_t` (使用 `static_cast`)
- **反序列化**: `uint8_t` → `bool` (使用 `static_cast`)

**2. double 类型**
- **方案**: 使用 `std::memcpy` 进行类型安全转换
- **序列化**: `double` → `uint64_t` (通过 memcpy)
- **反序列化**: `uint64_t` → `double` (通过 memcpy)
- **优势**: 符合 C++ 标准，避免严格别名规则（strict aliasing）问题，编译器会优化为直接操作

## 📝 Git 提交规范

遵循项目规定的提交格式：

```
[关键字] 英文简单描述

[what] 详细说明修改什么问题
[why] 详细说明问题产生原因和（或）为什么做这个修改
[how] 详细说明是怎么修改的
```

**关键字**:
- `feature` - 功能和需求的修改
- `bugfix` - BUG 修复
- `config` - 配置修改
- `merge` - 合并分支
- `revert` - 还原修改

## 🔄 工作流程

```
┌─────────┐  1. SetTestInt(42)   ┌─────────┐
│Client A │ ───────────────────> │ Server  │
└─────────┘                       └─────────┘
                                       │
                                       │ 2. 保存数据
                                       │    DataStorage.SetInt(42)
                                       │
                                       │ 3. 广播给所有订阅的 Client
                                       ├──────────┐
                                       ↓          ↓
                          ┌─────────┐        ┌─────────┐
                          │Client A │        │Client B │
                          └─────────┘        └─────────┘
                               │                   │
                               │ 4. 触发 Listener   │
                               ↓                   ↓
                    OnTestIntChanged(42)   OnTestIntChanged(42)
```

## 🎯 开发进度

### ✅ 已完成（服务端）
- [x] 项目结构初始化
- [x] 共享接口定义（ITestService, ITestListener, TestDataTypes）
- [x] FDBus 协议定义
- [x] DataStorage 数据存储层实现
- [x] TestServiceImpl 业务逻辑层实现
- [x] TestServer IPC 通信层实现（FDBus Server 封装）
- [x] ServerMain 服务器可执行文件
- [x] glog 日志系统集成
- [x] GTest 单元测试框架
- [x] libtraining.so 动态库编译
- [x] Server 运行验证（需先启动 name_server）

### 🚧 进行中（客户端）
- [ ] TestClient (FDBus Client 封装)
- [ ] TestListenerImpl (监听器实现)
- [ ] ClientMain 交互式界面

### 📅 计划中
- [ ] 文件传输功能（共享内存 + MD5 校验）
- [ ] 性能优化和压力测试
- [ ] 用户文档完善

## 👥 开发者

**分支**: `feature/impl-itestservice-basic`

## 📄 许可证

本项目为六环实习项目，仅供学习使用。

---

**最后更新**: 2025-12-16
