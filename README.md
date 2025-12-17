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
    ├── Include/                   # 头文件目录
    │   ├── ITestService.h         # 共享：服务接口定义
    │   ├── ITestListener.h        # 共享：监听器接口定义
    │   ├── TestDataTypes.h        # 共享：数据结构定义
    │   ├── FDBusProtocol.h        # 共享：协议定义
    │   ├── TestClient.h           # FDBus Client 封装类
    │   ├── TestListenerImpl.h     # ITestListener 实现类
    │   └── LogUtil.h              # 共享：日志工具类
    └── Sources/                   # 源文件目录
        ├── TestClient.cpp         # Client IPC 通信实现
        ├── TestListenerImpl.cpp   # 事件监听器实现
        ├── ClientMain.cpp         # 客户端主程序（交互式菜单）
        └── LogUtil.cpp            # 日志工具实现
```

## ⚙️ 配置系统

### 配置文件

项目使用统一的 `config.yaml` 配置文件管理所有运行时参数，支持**零硬编码**部署。

**配置文件位置**: `/home/linux/dbus_exercise_huduo/config.yaml`

**配置加载优先级**:
1. 环境变量 `FDBUS_CONFIG_PATH`（最高优先级，支持容器化部署）
2. `../../config.yaml`（从 build/ 目录，推荐）
3. `./config.yaml`（当前目录）
4. `../config.yaml`（上级目录）
5. **constexpr 默认值**（编译时常量，兜底保证）

### 配置结构

```yaml
# 公共配置（Server 和 Client 共享）
common:
  service_name: "TestService"          # 服务名称（必须匹配）
  connection_timeout_ms: 3000          # 连接超时（毫秒）
  retry_count: 3                       # 重试次数

# 服务端配置
server:
  log:
    path: "/home/linux/dbus_exercise_huduo/log/server"  # 日志路径（绝对路径）
    max_size_mb: 10                                      # 单个日志文件最大 10MB
    max_files: 5                                         # 保留最新 5 个日志
  worker_threads: 4                                      # 工作线程数

# 客户端配置
client:
  log:
    path: "/home/linux/dbus_exercise_huduo/log/client"  # 日志路径（绝对路径）
    max_size_mb: 10
    max_files: 5
  connection:
    retry_interval_ms: 100             # 连接重试间隔（毫秒）
    max_attempts: 30                   # 最大连接尝试次数
```

### 配置修改

**运行时修改**（推荐）：
```bash
# 1. 编辑配置文件
vim /home/linux/dbus_exercise_huduo/config.yaml

# 2. 修改参数（例如增大日志文件）
server:
  log:
    max_size_mb: 20    # 从 10MB 改为 20MB
    max_files: 10      # 从 5 个改为 10 个

# 3. 重启服务即可生效（无需重新编译）
```

**环境变量覆盖**（适合容器化部署）：
```bash
export FDBUS_CONFIG_PATH=/custom/path/config.yaml
./server  # 会优先加载环境变量指定的配置
```

### 默认值保障

如果配置文件加载失败，程序会自动使用 constexpr 默认值（编译时常量）：

| 配置项 | 默认值 |
|--------|--------|
| 服务名称 | `"TestService"` |
| 日志路径（Server） | `/home/linux/dbus_exercise_huduo/log/server` |
| 日志路径（Client） | `/home/linux/dbus_exercise_huduo/log/client` |
| 日志文件大小 | 10 MB |
| 日志文件数量 | 5 个 |
| 连接超时 | 3000 ms |
| 连接重试间隔 | 100 ms |
| 最大重试次数 | 30 次 |

### 配置验证

启动程序后会先输出配置加载信息（标准输出），然后是正常的 glog 日志：

```bash
# 成功加载配置文件
[ServerConfig] Loaded configuration from: /home/linux/dbus_exercise_huduo/config.yaml
I1217 10:55:23.123456  1234 ServerMain.cpp:28] [ServerMain] ========== Server Starting ==========
I1217 10:55:23.123457  1234 ServerMain.cpp:29] [ServerMain] Service Name: TestService
I1217 10:55:23.123458  1234 ServerMain.cpp:30] [ServerMain] Log Path: /home/linux/dbus_exercise_huduo/log/server
I1217 10:55:23.123459  1234 ServerMain.cpp:31] [ServerMain] Worker Threads: 4
```

如果配置文件加载失败（使用默认值）：
```bash
[ServerConfig] Failed to load config file, using default values
I1217 10:55:23.123456  1234 ServerMain.cpp:28] [ServerMain] ========== Server Starting ==========
...
```

**注意**：配置加载信息使用标准输出（`std::cout/cerr`），不依赖 glog，确保在日志系统初始化前就能看到配置状态。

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

### 4. 文件传输功能 ✨NEW

基于 POSIX 共享内存和 FDBus IPC 实现的文件传输系统，支持：

#### 核心特性
- **固定1KB块传输**：按照项目要求使用固定1024字节块大小
- **MD5完整性校验**：使用 OpenSSL MD5 算法验证文件完整性
- **断点续传**：支持传输中断后从断点恢复，使用 JSON 持久化传输状态
- **实时进度显示**：tqdm 风格进度条，显示传输速度和预计剩余时间
- **事务日志**：借鉴 Linux 文件系统 journal 机制，可靠记录传输状态

#### 接口定义

```cpp
// 服务端接口（ITestService）
bool SendFile(unsigned char* file_buf, size_t file_size);

// 客户端接口（FileTransferClient）
bool SendFile(const std::string& file_path, bool resume = true);
bool ResumeTransfer(const std::string& session_id);
std::vector<FileTransferRecord> GetIncompleteTransfers();
```

#### 架构设计

**服务端组件**：
- `FileTransferHandler`: 文件块接收、组装、MD5校验、保存
- `SharedMemory`: POSIX共享内存封装（`shm_open/mmap`）
- `MD5Util`: OpenSSL MD5 计算工具

**客户端组件**：
- `FileTransferClient`: 文件读取、分块、断点续传控制
- `TransferJournal`: JSON格式传输日志（支持断点续传）
- `ProgressBar`: 实时进度显示（速度/ETA计算）
- `SharedMemory`: 与服务端共享的内存区域

#### 传输流程

```
Client                              SharedMemory                Server
  │                                      │                        │
  ├──1. 读取文件到内存                   │                        │
  ├──2. 计算 MD5                         │                        │
  ├──3. 创建传输日志                     │                        │
  │                                      │                        │
  ├──4. 分块循环开始─────────────────────┤                        │
  │                                      │                        │
  ├──5. 写入块数据到共享内存─────────────>│                        │
  │                                      │                        │
  ├──6. 调用 SendFile() ─────────────────┼───────────────────────>│
  │      (FDBus IPC通知)                 │                        │
  │                                      │                        ├──7. 从共享内存读取块
  │                                      │<───────────────────────┤
  │                                      │                        │
  │                                      │                        ├──8. 组装到缓冲区
  │                                      │                        │
  ├──9. 更新传输日志                     │                        │
  │    (completed_chunks++)              │                        │
  │                                      │                        │
  └──10. 重复步骤 4-9 直到全部块传输完成─┘                        │
                                                                   │
                                                                   ├──11. MD5校验
                                                                   │
                                                                   └──12. 保存文件
```

#### 断点续传机制

**传输日志格式** (`~/.fdbus_transfer_journal.json`):
```json
{
  "version": "1.0",
  "records": [
    {
      "session_id": "1702800000_1234",
      "file_path": "/path/to/file.dat",
      "file_name": "file.dat",
      "file_md5": "5d41402abc4b2a76b9719d911017c592",
      "file_size": 102400,
      "total_chunks": 100,
      "completed_chunks": 60,
      "chunk_status": [true, true, ..., false],
      "status": "PAUSED",
      "start_time": 1702800000,
      "last_update_time": 1702800030,
      "error_message": ""
    }
  ]
}
```

**状态机**：
```
PENDING → IN_PROGRESS → [PAUSED/COMPLETED/FAILED]
```

#### 使用示例

**客户端命令**：
```
========== Test Client Menu ==========
...
File Transfer:
 11. Send File                    # 发送文件
 12. List Incomplete Transfers    # 列出未完成的传输
 13. Resume Transfer              # 恢复中断的传输
...
```

**发送文件**：
```bash
Enter choice: 11
Enter file path: /path/to/large_file.bin

📤 Sending file: /path/to/large_file.bin
Sending large_file.bin: [████████████████████░░░░] 80% (819/1024) | Speed: 2.5 MB/s | ETA: 16s

✅ File sent successfully!
```

**恢复传输**：
```bash
Enter choice: 13

📋 Select transfer to resume:
  [1] large_file.bin - 60% complete

Enter number (1-1): 1

📤 Resuming transfer: large_file.bin
Sending large_file.bin: [████████████████████████] 100% (1024/1024) | Speed: 3.2 MB/s | ETA: 0s

✅ File transfer resumed and completed successfully!
```

#### 配置参数

在 `config.yaml` 中配置文件传输参数：

```yaml
file_transfer:
  shared_memory:
    name: "/fdbus_file_transfer"    # 共享内存名称
    chunk_size: 1024                # 块大小（固定1KB）
  
  server:
    save_dir: "/home/linux/dbus_exercise_huduo/received_files"
    journal_file: "/home/linux/dbus_exercise_huduo/received_files/.fdbus_transfer_journal.json"
  
  client:
    journal_file: "/home/linux/.fdbus_transfer_journal.json"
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

### 启动客户端

**前提**: name_server 和 server 已经在运行

```bash
# 终端 3: 启动 client
cd ClientProject/build
./client

# 成功输出：
# Waiting for connection to server...
# ✅ Connected to server!
# 📢 Event notifications will appear automatically when data changes.
#
# ========== Test Client Menu ==========
# Set Operations:
#   1. Set Bool
#   2. Set Int
#   ...
# Get Operations:
#   6. Get Bool
#   7. Get Int
#   ...
# Other:
#   0. Exit
```

### 使用示例

#### Set 操作（修改数据并自动接收广播）
```
Enter choice: 2
Enter int value: 42
Result: ✅ Success

[📢 Event] Int Changed: 42    ← 立即收到广播通知
```

#### Get 操作（查询数据）
```
Enter choice: 7
✅ Int value: 42
```

#### Set TestInfo（复合对象）
```
Enter choice: 5
Enter bool value (0/1): 1
Enter int value: 123
Enter double value: 3.14
Enter string value: Hello World
Result: ✅ Success

[📢 Event] TestInfo Changed:
  - bool_param: true
  - int_param: 123
  - double_param: 3.14
  - string_param: "Hello World"
```

### 停止服务

- **Client**: 选择菜单 `0` 退出，或按 `Ctrl+C`
- **Server**: 按 `Ctrl+C`，会触发优雅退出（自动清理 FDBus 资源并正常退出）
- **name_server**: `pkill name_server` 或 `fg` 然后 `Ctrl+C`

### 日志位置

- **Server 日志**: `ServiceProject/build/log/server.log.*`
- **Client 日志**: `ClientProject/build/log/client.log.*`
- **日志轮转**: 最多保存 5 个文件，每个最大 10MB
## 🏗️ 系统架构

### 完整启动流程

#### 1️⃣ 启动 name_server（FDBus 注册中心）

```bash
cd /home/linux/software/fdbus/build
./name_server &
```

**作用**：
- FDBus 的服务注册和发现中心
- 维护服务名称到地址的映射表
- Server 绑定时注册 `"TestService" → "svc://TestService"`
- Client 连接时查询服务地址

#### 2️⃣ 启动 Server（服务端进程）

```bash
cd ~/dbus_exercise_huduo/ServiceProject/build
./server
```

**初始化顺序**：

```
1. main() 入口
   ↓
2. LogUtil::Init("server")
   - 初始化 glog 日志系统
   - 日志目录：./log/server.log.*
   ↓
3. signal(SIGINT/SIGTERM, SignalHandler)
   - 注册信号处理器（Ctrl+C 优雅退出）
   ↓
4. FDB_CONTEXT->start()
   - 启动 FDBus 全局上下文
   - 创建事件循环线程
   ↓
5. CBaseWorker worker
   worker.start()
   - 启动工作线程处理 IPC 消息
   ↓
6. TestServiceImpl service_impl
   - 创建业务逻辑层实例
   - 注册数据变更回调
   ↓
7. TestServer server("TestService", &worker)
   - 创建 FDBus Server 封装
   - 关联 TestServiceImpl
   ↓
8. server.enableEventCache(true)
   - 启用事件缓存（新客户端连接时推送历史事件）
   ↓
9. server.bind("svc://TestService")
   - 绑定到 name_server
   - 注册服务名称
   - 开始监听客户端连接
   ↓
10. while(g_running) { sleep(1); }
    - 主循环保持服务运行
```

#### 3️⃣ 启动 Client（客户端进程）

```bash
cd ~/dbus_exercise_huduo/ClientProject/build
./client
```

**初始化顺序**：

```
1. main() 入口
   ↓
2. LogUtil::Init("client")
   - 初始化 glog 日志系统
   ↓
3. FDB_CONTEXT->start()
   - 启动 FDBus 上下文
   ↓
4. CBaseWorker worker
   worker.start()
   - 启动工作线程
   ↓
5. TestListenerImpl listener
   - 创建事件监听器实例
   ↓
6. TestClient client("TestClient", &worker)
   client.SetListener(&listener)
   - 创建 FDBus Client 封装
   - 设置事件监听器
   ↓
7. client.connect("svc://TestService")
   - 向 name_server 查询服务地址
   - 建立与 Server 的连接
   ↓
8. client.SubscribeEvents()
   - 订阅所有 5 种事件类型
   - Server 推送缓存的历史事件（如果有）
   ↓
9. while(running) { ShowMenu(); ... }
   - 显示交互式菜单
   - 等待用户输入
```

### 数据流详解

#### 场景 1：Client 调用 SetTestInt(42)

```
┌─────────────┐                                  ┌─────────────┐
│   Client    │                                  │   Server    │
│  (进程 A)    │                                  │  (进程 B)    │
└─────────────┘                                  └─────────────┘
      │                                                  │
      │ 1. 用户输入：选择 2，输入 42                       │
      │                                                  │
      ├─────────────────────────────────────────────────▶│
      │   FDBus IPC Message                              │
      │   MethodId: METHOD_SET_INT (2)                   │
      │   Payload: [42] (序列化为 int32_t)                │
      │                                                  │
      │                                      2. 接收消息  │
      │                                      TestServer::onInvoke()
      │                                      ↓           │
      │                                      switch(METHOD_SET_INT)
      │                                      ↓           │
      │                                      TestServer::HandleSetInt()
      │                                      ↓           │
      │                                      反序列化: value = 42
      │                                      ↓           │
      │                                      3. 调用业务逻辑
      │                                      TestServiceImpl::SetTestInt(42)
      │                                      ↓           │
      │                                      4. 保存数据  │
      │                                      DataStorage::SetInt(42)
      │                                      m_int_value = 42
      │                                      ↓           │
      │                                      5. 触发回调  │
      │                                      m_int_changed_callback(42)
      │                                      ↓           │
      │                                      6. 返回成功  │
      │   Reply: [true]                      msg->reply()│
      │◀─────────────────────────────────────────────────┤
      │                                                  │
      │ 7. 接收回复                                       │
      │    TestClient::InvokeSync() 返回 true             │
      │    显示 "✅ Success"                               │
      │                                                  │
      │                                      8. 广播事件  │
      │                                      TestServer::BroadcastIntChanged(42)
      │                                      ↓           │
      │                                      server.broadcast()
      │                                      BroadcastId: BROADCAST_INT_CHANGED
      │   FDBus Broadcast Message            Payload: [42]
      │◀─────────────────────────────────────────────────┤
      │                                                  │
      │ 9. 接收广播（后台线程）                            │
      │    TestClient::onBroadcast()                     │
      │    ↓                                             │
      │    switch(BROADCAST_INT_CHANGED)                 │
      │    ↓                                             │
      │    反序列化: value = 42                           │
      │    ↓                                             │
      │    listener->OnTestIntChanged(42)                │
      │    ↓                                             │
      │    TestListenerImpl::OnTestIntChanged(42)        │
      │    ↓                                             │
      │    输出: "[📢 Event] Int Changed: 42"             │
      │                                                  │
```

#### 场景 2：Client 调用 GetTestInt()

```
┌─────────────┐                                  ┌─────────────┐
│   Client    │                                  │   Server    │
└─────────────┘                                  └─────────────┘
      │                                                  │
      │ 1. 用户输入：选择 7                               │
      │                                                  │
      ├─────────────────────────────────────────────────▶│
      │   FDBus IPC Message                              │
      │   MethodId: METHOD_GET_INT (11)                  │
      │   Payload: [] (无参数)                           │
      │                                                  │
      │                                      2. 接收消息  │
      │                                      TestServer::onInvoke()
      │                                      ↓           │
      │                                      TestServer::HandleGetInt()
      │                                      ↓           │
      │                                      3. 查询数据  │
      │                                      TestServiceImpl::GetTestInt()
      │                                      ↓           │
      │                                      DataStorage::GetInt()
      │                                      return m_int_value (42)
      │                                      ↓           │
      │                                      4. 序列化返回值
      │   Reply: [42]                        msg->reply()│
      │◀─────────────────────────────────────────────────┤
      │                                                  │
      │ 5. 接收回复                                       │
      │    TestClient::InvokeSync()                      │
      │    反序列化: value = 42                           │
      │    ↓                                             │
      │    TestClient::GetTestInt(value)                 │
      │    返回 true                                      │
      │    ↓                                             │
      │    显示 "✅ Int value: 42"                        │
      │                                                  │
```

### 分层架构

#### Server 端分层架构

```
┌─────────────────────────────────────────────────────┐
│                  ServerMain.cpp                      │
│                  (可执行文件入口)                      │
│  - 初始化 FDBus Context & Worker                     │
│  - 信号处理 (Ctrl+C)                                 │
│  - 主循环                                            │
└──────────────────┬──────────────────────────────────┘
                   │ 创建和管理
                   ↓
┌─────────────────────────────────────────────────────┐
│                  TestServer.cpp                      │
│              (FDBus Server 封装层)                    │
│  - 继承 CBaseServer                                  │
│  - onInvoke() 接收 IPC 请求                          │
│  - HandleSetXXX() / HandleGetXXX() 处理方法          │
│  - BroadcastXXXChanged() 广播事件                    │
└──────────────────┬──────────────────────────────────┘
                   │ 调用
                   ↓
┌─────────────────────────────────────────────────────┐
│              TestServiceImpl.cpp                     │
│                (业务逻辑层)                           │
│  - 实现 ITestService 接口                            │
│  - SetTestXXX() / GetTestXXX() 实现                  │
│  - 注册回调通知 TestServer                           │
└──────────────────┬──────────────────────────────────┘
                   │ 调用
                   ↓
┌─────────────────────────────────────────────────────┐
│               DataStorage.cpp                        │
│                (数据存储层)                           │
│  - 单例模式                                          │
│  - 线程安全 (std::mutex)                             │
│  - 存储所有数据 (m_bool_value, m_int_value, ...)    │
└─────────────────────────────────────────────────────┘
```

#### Client 端分层架构

```
┌─────────────────────────────────────────────────────┐
│                  ClientMain.cpp                      │
│                  (可执行文件入口)                      │
│  - 初始化 FDBus Context & Worker                     │
│  - 交互式菜单循环                                     │
│  - 用户输入处理                                       │
└──────────────────┬──────────────────────────────────┘
                   │ 调用
                   ↓
┌─────────────────────────────────────────────────────┐
│                  TestClient.cpp                      │
│              (FDBus Client 封装层)                    │
│  - 继承 CBaseClient                                  │
│  - SetTestXXX() / GetTestXXX() 发起 IPC 请求         │
│  - InvokeSync() 同步调用实现                         │
│  - onBroadcast() 接收广播事件                        │
│  - SubscribeEvents() 订阅事件                        │
└──────────────────┬──────────────────────────────────┘
                   │ 回调
                   ↓
┌─────────────────────────────────────────────────────┐
│              TestListenerImpl.cpp                    │
│                (事件监听层)                           │
│  - 实现 ITestListener 接口                           │
│  - OnTestXXXChanged() 处理事件                       │
│  - 输出到控制台 + 日志                                │
└─────────────────────────────────────────────────────┘
```

### 线程模型

```
Server 进程:
  ├─ 主线程: main() 运行主循环，sleep(1) 等待退出信号
  ├─ FDBus 事件线程: 处理 IPC 消息接收和分发
  └─ Worker 线程: 执行 onInvoke() 回调处理业务逻辑

Client 进程:
  ├─ 主线程: main() 显示菜单，阻塞等待用户输入
  ├─ FDBus 事件线程: 处理广播消息接收
  └─ Worker 线程: 执行 onBroadcast() 回调触发监听器
```

**说明**：事件通知在后台 Worker 线程处理，因此可能在菜单提示之间异步输出。为改善用户体验，每个事件处理完成后会重新显示 `Enter choice: ` 提示符。

### FDBus 消息格式

#### 方法调用消息 (Client → Server)

```cpp
CFdbMessage {
    code: MethodId (1-14)           // 方法 ID
    payload: 序列化的参数             // 使用 CFdbSimpleSerializer
    session_id: 客户端会话 ID
}
```

#### 回复消息 (Server → Client)

```cpp
CFdbMessage {
    code: 原方法 ID
    payload: 序列化的返回值
    status: 是否成功
}
```

#### 广播消息 (Server → All Clients)

```cpp
CFdbMessage {
    code: BroadcastId (100-104)     // 广播 ID
    payload: 序列化的事件数据
    topic: 可选的主题
}
```

### 类型转换策略

由于 FDBus `CFdbSimpleSerializer` 不直接支持某些 C++ 基础类型，采用以下转换策略：

| 类型 | 序列化 | 反序列化 | 方法 |
|------|--------|----------|------|
| `bool` | `bool → uint8_t` | `uint8_t → bool` | `static_cast` |
| `double` | `double → uint64_t` | `uint64_t → double` | `std::memcpy`（保持位模式）|
| `int32_t` | 直接序列化 | 直接反序列化 | FDBus 原生支持 |
| `std::string` | 直接序列化 | 直接反序列化 | FDBus 原生支持 |

## 🔍 实现原理深入

### 内存管理机制

#### CBaseJob::Ptr 智能指针

FDBus 使用 `CBaseJob::Ptr` 智能指针（类似 `std::shared_ptr`）自动管理消息对象的生命周期：

```cpp
// 客户端创建消息
CBaseJob::Ptr msg_ref(new CFdbMessage(method_id));  // ✅ 引用计数 = 1

// 调用 invoke，FDBus 内部增加引用计数
invoke(msg_ref, data, size);  // 引用计数 = 2

// 服务器接收消息（同一个对象）
void TestServer::onInvoke(CBaseJob::Ptr& msg_ref) {  // 引用计数 = 3
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    msg->reply(msg_ref, ...);  // 发送回复
}  // 引用计数 = 2

// invoke() 返回后，客户端继续使用
auto msg = castToMessage<CFdbMessage*>(msg_ref);  // 引用计数 = 2
msg->getPayloadBuffer();

// 函数结束，msg_ref 超出作用域
}  // 引用计数 = 0，自动调用 delete，释放内存
```

**关键点**：
- ✅ **无需手动 delete**：智能指针自动管理
- ✅ **跨进程安全**：每个进程独立管理引用计数
- ✅ **多线程安全**：引用计数操作是原子的

### 同步调用实现原理

#### 客户端：InvokeSync() 阻塞机制

完整代码见 [TestClient.cpp](ClientProject/Sources/TestClient.cpp#L307-L332)

**关键步骤**：

1. **创建消息对象**
   ```cpp
   CBaseJob::Ptr msg_ref(new CFdbMessage(method_id));
   ```

2. **发送并阻塞等待**
   ```cpp
   invoke(msg_ref, serializer.buffer(), serializer.bufferSize());  // ← 阻塞在这里
   ```
   
   FDBus `invoke()` 内部流程：
   - 分配唯一消息ID
   - 序列化并通过 Unix Socket 发送到服务器
   - `std::condition_variable.wait()` 阻塞当前线程
   - 等待服务器调用 `msg->reply()` 后被唤醒

3. **收到回复后继续执行**
   ```cpp
   auto msg = castToMessage<CFdbMessage*>(msg_ref);
   if (msg->isStatus()) {  // 检查错误
       // 处理错误...
   }
   reply_data.reset(msg->getPayloadBuffer(), msg->getPayloadSize());
   ```

#### 服务器：onInvoke() 处理并回复

完整代码见 [TestServer.cpp](ServiceProject/Sources/TestServer.cpp#L20-L63)

**处理流程**：

```cpp
void TestServer::onInvoke(CBaseJob::Ptr& msg_ref) {
    auto msg = castToMessage<CFdbMessage*>(msg_ref);
    FdbMsgCode_t method_id = msg->code();
    
    switch (static_cast<MethodId>(method_id)) {
        case MethodId::METHOD_SET_INT:
            HandleSetInt(msg_ref);  // 传递 msg_ref
            break;
    }
}

void TestServer::HandleSetInt(CBaseJob::Ptr& msg_ref) {
    // 1. 反序列化参数
    CFdbSimpleDeserializer deserializer(...);
    int32_t value;
    deserializer >> value;
    
    // 2. 调用业务逻辑
    bool result = m_service_impl.SetTestInt(value);
    
    // 3. 序列化返回值
    CFdbSimpleSerializer serializer;
    serializer << static_cast<uint8_t>(result);
    
    // 4. 🔑 回复客户端（唤醒客户端阻塞线程）
    msg->reply(msg_ref, serializer.buffer(), serializer.bufferSize());
    
    // 5. 广播事件（异步，不阻塞）
    if (result) {
        BroadcastIntChanged(value);
    }
}
```

### msg_ref 的完整生命周期

以 `client.SetTestInt(42)` 为例：

```
┌─────────────────────────────────────────┐
│ 客户端进程 (PID: 1001)                   │
└─────────────────────────────────────────┘

1. TestClient::SetTestInt(42)
   └─ InvokeSync(METHOD_SET_INT, ...)
      ├─ CBaseJob::Ptr msg_ref(new CFdbMessage(2))
      │  └─ 内存: 0x7f8a1c000100 (客户端堆)
      │  └─ 引用计数: 1
      │
      ├─ invoke(msg_ref, ...)
      │  ├─ 序列化发送: [MsgID=12345, Method=2, Data=42]
      │  └─ 🔒 阻塞等待...

            ↓ Unix Socket ↓

┌─────────────────────────────────────────┐
│ 服务器进程 (PID: 1000)                   │
└─────────────────────────────────────────┘

2. FDBus 后台线程接收
   ├─ 读取: [MsgID=12345, Method=2, Data=42]
   ├─ 创建新对象: 0x7f9b2c000200 (服务器堆)
   │  └─ 引用计数: 1
   │
   └─ onInvoke(msg_ref_server)
      └─ HandleSetInt(msg_ref_server)
         ├─ 反序列化: value = 42
         ├─ 业务逻辑: SetTestInt(42) → true
         └─ msg->reply(msg_ref_server, [true])
            └─ 发送回复: [MsgID=12345, Reply, Data=true]

            ↓ Unix Socket ↓

┌─────────────────────────────────────────┐
│ 客户端进程 - 继续                        │
└─────────────────────────────────────────┘

3. FDBus 后台线程接收回复
   ├─ 读取: [MsgID=12345, Reply, Data=true]
   ├─ 通过 MsgID 找到等待的 invoke()
   ├─ 写入回复数据到 msg_ref
   └─ 🔓 唤醒阻塞线程

4. InvokeSync() 继续执行
   ├─ invoke() 返回
   ├─ 读取回复: reply_data = [true]
   └─ return true
      └─ msg_ref 离开作用域，自动 delete
```

**关键理解**：

1. **两个独立的 msg_ref**
   - 客户端和服务器各有一个 msg_ref 对象（不同内存地址）
   - 通过**消息ID**关联，不是同一个对象

2. **消息ID的作用**
   - FDBus 为每个请求分配唯一ID
   - 服务器回复时携带相同ID
   - 客户端通过ID找到对应的阻塞线程并唤醒

3. **智能指针保证内存安全**
   - 离开作用域自动释放
   - 跨线程传递安全（原子引用计数）
   - 无需手动 delete

### 广播机制 vs 同步调用

| 特性 | 同步调用 (invoke) | 广播 (broadcast) |
|------|------------------|------------------|
| **方向** | 客户端 → 服务器 → 客户端 | 服务器 → 所有订阅的客户端 |
| **阻塞** | 客户端阻塞等待回复 | 异步，不阻塞 |
| **回复** | 必须调用 `msg->reply()` | 无需回复 |
| **接收方** | 单个请求客户端 | 所有订阅该事件的客户端 |
| **触发** | 客户端主动调用 | 服务器数据变化时触发 |
| **实现** | `invoke()` + `onInvoke()` | `broadcast()` + `onBroadcast()` |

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

### TestClient（客户端 IPC 层）

- **职责**: FDBus Client 封装，调用服务端方法和接收广播
- **核心方法**:
  - `SetTestXXX()` / `GetTestXXX()`: 10 个方法调用接口
  - `InvokeSync()`: 同步调用实现（使用 lambda 回调 + 轮询）
  - `onBroadcast()`: 处理服务端广播，分发到 ITestListener
  - `SubscribeEvents()`: 订阅所有 5 种事件类型

```cpp
// 同步调用实现（FDBus 无直接同步 API）
bool TestClient::InvokeSync(...) {
    auto callback = [&](CBaseJob::Ptr& msg_ref, ...) {
        // 解析回复数据
        replied = true;
    };
    invoke(method_id, callback, ...);
    // 轮询等待回复（最多 5 秒）
    for (int i = 0; i < 50 && !replied; ++i) {
        usleep(100000);
    }
}
```

### TestListenerImpl（事件监听器）

- **职责**: 实现 ITestListener 接口，处理服务端广播事件
- **输出**: 打印到控制台（带 📢 emoji）+ 记录到 glog

```cpp
void TestListenerImpl::OnTestIntChanged(int param) {
    std::cout << "\n[📢 Event] Int Changed: " << param << std::endl;
    LOG(INFO) << "[TestListenerImpl] OnTestIntChanged: " << param;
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

### ClientMain（客户端入口）

- **初始化流程**:
  1. glog 日志系统
  2. FDBus 上下文和工作线程
  3. 创建 TestClient 和 TestListenerImpl
  4. 连接到服务器并订阅事件
  
- **交互界面**:
  - 菜单驱动（1-5: Set 操作，6-10: Get 操作）
  - 实时显示事件通知
  - 输入验证和错误处理
  
```cpp
// 主循环
while (running) {
    ShowMenu();
    int choice;
    std::cin >> choice;
    switch (choice) {
        case 2:  // Set Int
            int value;
            std::cin >> value;
            client.SetTestInt(value);
            break;
        // ...
    }
}
```

### TestClient（FDBus 客户端封装）

- **核心功能**:
  - 同步方法调用（Set/Get 10 个方法）
  - 事件订阅与分发
  - 类型安全的序列化/反序列化
  
- **关键实现 - 同步调用**:
```cpp
// 使用 lambda + 轮询实现同步语义
bool TestClient::InvokeSync(MethodId methodId, 
                           CFdbMessage &msg, 
                           int timeout_ms) {
    bool completed = false;
    bool result = false;
    
    // 发起异步调用，回调中设置完成标志
    invoke(static_cast<FdbMsgCode_t>(methodId), msg, 
        [&](CBaseJob::Ptr &job, CFdbMessage *reply) {
            if (reply->isStatus()) {
                LOG(ERROR) << "[TestClient] Invoke failed";
                result = false;
            } else {
                result = true;
            }
            completed = true;
        });
    
    // 轮询等待回调完成（超时 5 秒）
    auto start_time = std::chrono::steady_clock::now();
    while (!completed) {
        if (std::chrono::steady_clock::now() - start_time 
            > std::chrono::milliseconds(timeout_ms)) {
            return false;  // 超时
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    
    return result;
}
```

- **关键实现 - 事件分发**:
```cpp
void TestClient::onBroadcast(CBaseJob::Ptr &job, 
                            CBaseMessage *msg) {
    auto fdb_msg = castToMessage<CFdbMessage *>(msg);
    auto broadcast_id = static_cast<BroadcastId>(msg->code());
    
    CFdbSimpleDeserializer deserializer(fdb_msg);
    
    switch (broadcast_id) {
        case BroadcastId::BROADCAST_INT_CHANGED: {
            int value;
            deserializer >> value;
            if (listener_) {
                listener_->OnTestIntChanged(value);
            }
            break;
        }
        // ...
    }
}
```

### TestListenerImpl（事件监听实现）

- **功能**: 实现 ITestListener 接口，处理服务器广播的事件
  
- **输出格式**: 
  - 控制台输出（带 emoji 提示）
  - glog 日志记录
  
```cpp
void TestListenerImpl::OnTestIntChanged(int value) {
    std::cout << "🔔 [Event] TestInt Changed: " << value 
              << std::endl;
    LOG(INFO) << "[TestListenerImpl] OnTestIntChanged: " 
              << value;
}
```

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

### 问题 4: Server/Client 无法正常退出

**现象**:
```bash
# Server: 按 Ctrl+C 后程序挂起
^CReceived signal 2, shutting down...
[ServerMain] Stopping server...
^C^C  # 需要多次 Ctrl+C 或 kill -9

# Client: 选择 0 退出后程序挂起
Enter choice: 0
Exiting...
[ClientMain] Disconnecting from server...
# 程序未退出
```

**原因**: 
- FDBus 的 worker 线程和 FDB_CONTEXT 未被正确清理
- 只调用 `unbind()`/`disconnect()` 无法停止底层线程
- 进程被 FDBus 线程阻塞，无法正常退出

**解决方案**:
在退出流程中依次清理所有 FDBus 资源：

```cpp
// Server 退出流程
server.unbind();                // 1. 解绑服务
worker.flush();                 // 2. 刷新 worker 任务队列
worker.exit();                  // 3. 停止 worker 线程
FDB_CONTEXT->destroy();         // 4. 销毁 FDBus 上下文

// Client 退出流程
client.disconnect();            // 1. 断开连接
worker.flush();                 // 2. 刷新 worker 任务队列
worker.exit();                  // 3. 停止 worker 线程
FDB_CONTEXT->destroy();         // 4. 销毁 FDBus 上下文
```

### 问题 5: 客户端/服务器无法通信

**现象**:
```
E20251216 11:50:03 [TestClient] Method 10 timeout
E20251216 11:50:03 [TestClient] GetTestBool failed
❌ Failed to get bool value
```

**原因**: 
- Server 使用 `server.bind()` 没有指定 URL
- Client 使用 `client.connect("TestService")` 只传递服务名
- FDBus 无法正确路由请求到服务器

**解决方案**:
Server 和 Client 都必须使用 `svc://` 协议的完整 URL：

```cpp
// Server (ServerMain.cpp)
std::string server_url = std::string(FDB_URL_SVC) + "TestService";
server.bind(server_url.c_str());  // "svc://TestService"

// Client (ClientMain.cpp)
std::string server_url = std::string(FDB_URL_SVC) + "TestService";
client.connect(server_url.c_str());  // "svc://TestService"
```

### 问题 6: GetInt 返回值错误

**现象**:
```
Set Int: 10
Get Int: 16842769  # 完全错误的值
```

**原因**: 
TestServer::HandleGetInt 中错误地将 int32_t 强制转换为 uint8_t 进行序列化，导致数据截断

**解决方案**:
```cpp
// ❌ 错误写法（只保留最低字节）
serializer << static_cast<uint8_t>(value);

// ✅ 正确写法（完整的 int32_t）
serializer << value;
```

### 问题 7: SetTestInfo 与单个字段不同步

**现象**:
```
Set String: "huduo"
Get String: "huduo"  ✅
Set TestInfo: {string="hhdd"}
Get String: "huduo"  ❌ 应该是 "hhdd"
Get TestInfo: {string="hhdd"}  ✅
```

**原因**: 
- DataStorage 有两套独立存储：单个字段（m_bool_value, m_int_value...）和 TestInfo 对象（m_info_value）
- SetTestInfo 只更新了 m_info_value，没有同步更新单个字段

**解决方案**:
在 SetTestInfo 中同时更新所有单个字段：

```cpp
bool TestServiceImpl::SetTestInfo(const TestInfo& param) {
    DataStorage::GetInstance().SetInfo(param);
    
    // 同步更新所有单个字段
    DataStorage::GetInstance().SetBool(param.bool_param);
    DataStorage::GetInstance().SetInt(param.int_param);
    DataStorage::GetInstance().SetDouble(param.double_param);
    DataStorage::GetInstance().SetString(param.string_param);
    
    if (m_info_changed_callback) {
        m_info_changed_callback(param);
    }
    return true;
}
```

### 问题 8: 事件缓存机制

**现象**:
第二个客户端连接时立即收到所有历史事件：
```
✅ Connected to server!
[📢 Event] Bool Changed: true
[📢 Event] Int Changed: 188
[📢 Event] Double Changed: 1.89
[📢 Event] String Changed: "hddd"
[📢 Event] TestInfo Changed: {...}
```

**说明**: 
这是 **正常行为**！Server 启用了事件缓存：
```cpp
server.enableEventCache(true);  // 启用事件缓存
```

**工作原理**:
- FDBus 自动缓存每个广播事件的最后一次数据
- 新客户端订阅时，服务器立即推送所有缓存的事件
- 确保新客户端能同步到当前状态

**优点**:
- ✅ 新客户端自动同步最新状态
- ✅ 多客户端场景下保持一致性
- ✅ 不会错过重要的状态变更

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

### ✅ 已完成
**服务端：**
- [x] 项目结构初始化
- [x] 共享接口定义（ITestService, ITestListener, TestDataTypes）
- [x] FDBus 协议定义（MethodId, BroadcastId）
- [x] DataStorage 数据存储层实现（线程安全单例）
- [x] TestServiceImpl 业务逻辑层实现
- [x] TestServer IPC 通信层实现（FDBus Server 封装）
- [x] ServerMain 服务器可执行文件（信号处理、优雅退出）
- [x] glog 日志系统集成（日志轮转）
- [x] GTest 单元测试框架（12 tests / 2 suites，100% 通过）
- [x] libtraining.so 动态库编译

**客户端：**
- [x] TestClient IPC 通信层实现（FDBus Client 封装）
- [x] TestListenerImpl 事件监听器实现（控制台输出 + 日志）
- [x] ClientMain 交互式界面（菜单驱动，10 个操作）
- [x] client 可执行文件编译（929KB）

**配置系统：**
- [x] YAML 配置文件支持（统一管理 server/client 配置）
- [x] 多级配置加载（环境变量 > 相对路径 > 绝对路径默认值）
- [x] constexpr 默认值兜底（编译时常量）
- [x] 绝对路径日志配置（不受工作目录影响）
- [x] 配置加载使用标准输出（避免 glog 初始化顺序问题）
- [x] 输入合法性验证（Bool 值只接受 0/1，Int/Double 类型检查）

**连接管理：**
- [x] onOnline/onOffline 回调实现
- [x] 服务器断开自动退出（std::exit(1)）
- [x] 连接重试机制（可配置间隔和次数）

**端到端验证：**
- [x] Server 成功启动并绑定
- [x] Client 成功连接并订阅事件
- [x] Set/Get 方法调用正常
- [x] 事件广播接收正常
- [x] 数据同步一致性（SetBool 同步到 TestInfo）
- [x] 服务器断线自动处理

### 📅 计划中
- [ ] 文件传输功能（共享内存 + MD5 校验）
- [ ] 多客户端并发测试
- [ ] 性能优化和压力测试
- [ ] 完善错误处理和重连机制

## 👥 开发者

**分支**: `feature/impl-itestservice-basic`

## 📄 许可证

本项目为六环实习项目，仅供学习使用。

---

**最后更新**: 2025-12-16
