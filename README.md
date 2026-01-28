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

### 动态库共享架构

本项目采用**动态库共享**设计，避免代码重复：
- **ServiceProject** 生成 `libtraining.so` 动态库，包含所有共享代码
- **ClientProject** 动态链接 `libtraining.so`，复用接口定义和工具类
- 修改共享代码时，只需修改 ServiceProject，ClientProject 自动使用新版本

**共享组件**（来自 libtraining.so）：
- **接口定义**：ITestService.h, ITestListener.h, TestDataTypes.h, FDBusProtocol.h
- **工具类**：LogUtil, MD5Util, SharedMemory
- **文件传输**：FileTransferHandler（服务端）、TransferJournal、FileTransferMetadata

**独立组件**：
- **ServiceProject**：DataStorage, TestServiceImpl, TestServer, ServerMain, ServerConfig
- **ClientProject**：TestClient, TestListenerImpl, ClientMain, FileTransferClient, ProgressBar, ClientConfig

```
dbus_exercise_huduo/
├── README.md                      # 项目说明文档（包含完整构建、调试、文件传输文档）
├── .gitignore                     # Git 忽略配置
├── config.yaml                    # 统一配置文件（服务端+客户端+文件传输）
├── 六环实习项目.md                 # 需求文档
├── scripts/                       # 构建和演示脚本目录
│   ├── build.sh                   # 一键构建脚本（支持 Debug/Release）
│   ├── demo_itestservice.sh        # ITestService 接口演示脚本（tmux 多窗格）
│   └── clean.sh                   # 清理脚本
├── .vscode/                       # VS Code 调试配置
│   ├── launch.json                # 调试配置（4个调试场景）
│   ├── tasks.json                 # 构建任务（6个任务）
│   └── settings.json              # 编辑器设置
├── ServiceProject/                # 服务端工程
│   ├── CMakeLists.txt             # 服务端构建配置（生成 libtraining.so）
│   ├── Include/                   # 头文件目录（共享给 ClientProject）
│   │   ├── ITestService.h         # 【共享】服务接口定义 + FileTransferMetadata
│   │   ├── ITestListener.h        # 【共享】监听器接口定义
│   │   ├── TestDataTypes.h        # 【共享】数据结构定义
│   │   ├── FDBusProtocol.h        # 【共享】FDBus 协议定义（方法ID、广播ID）
│   │   ├── DataStorage.h          # 数据存储单例类
│   │   ├── TestServiceImpl.h      # ITestService 实现类
│   │   ├── TestServer.h           # FDBus Server 封装类
│   │   ├── FileTransferHandler.h  # 【共享】文件传输服务端处理器
│   │   ├── SharedMemory.h         # 【共享】POSIX 共享内存封装
│   │   ├── TransferJournal.h      # 【共享】传输日志（JSON格式）
│   │   ├── MD5Util.h              # 【共享】MD5 校验工具（OpenSSL）
│   │   ├── Config.h               # 服务端配置加载器（ServerConfig）
│   │   └── LogUtil.h              # 【共享】日志工具类（glog）
│   ├── Sources/                   # 源文件目录
│   │   ├── DataStorage.cpp        # 键值存储实现
│   │   ├── TestServiceImpl.cpp    # 服务接口实现
│   │   ├── TestServer.cpp         # FDBus 服务端实现
│   │   ├── ServerMain.cpp         # 服务器可执行文件入口
│   │   ├── FileTransferHandler.cpp # 【libtraining.so】文件接收、组装、校验
│   │   ├── SharedMemory.cpp       # 【libtraining.so】共享内存操作
│   │   ├── TransferJournal.cpp    # 【libtraining.so】传输状态持久化
│   │   ├── MD5Util.cpp            # 【libtraining.so】MD5 计算实现
│   │   ├── Config.cpp             # 服务端配置解析实现
│   │   └── LogUtil.cpp            # 【libtraining.so】日志初始化
│   ├── Tests/                     # 单元测试目录（GTest）
│   │   ├── test_data_storage.cpp  # DataStorage 单元测试
│   │   └── test_service_impl.cpp  # TestServiceImpl 单元测试
│   ├── build-debug/               # Debug 构建输出（生成 libtraining.so）
│   └── build-release/             # Release 构建输出（.gitignore）
└── ClientProject/                 # 客户端工程
    ├── CMakeLists.txt             # 客户端构建配置（链接 libtraining.so）
    ├── Include/                   # 头文件目录（仅客户端特有组件）
    │   ├── TestClient.h           # FDBus Client 封装类
    │   ├── TestListenerImpl.h     # ITestListener 实现类
    │   ├── FileTransferClient.h   # 文件传输客户端（分块、断点续传）
    │   ├── ProgressBar.h          # 进度条显示（终端UI）
    │   ├── Config.h               # 客户端配置加载器（ClientConfig）
    │   └── TransferJournal.h      # 客户端优化版传输日志
    ├── Sources/                   # 源文件目录
    │   ├── TestClient.cpp         # Client IPC 通信实现
    │   ├── TestListenerImpl.cpp   # 事件监听器实现
    │   ├── ClientMain.cpp         # 客户端主程序（交互式菜单）
    │   ├── FileTransferClient.cpp # 文件读取、批量传输、续传控制
    │   ├── ProgressBar.cpp        # 进度条渲染
    │   ├── Config.cpp             # 客户端配置解析实现
    │   └── TransferJournal.cpp    # 客户端优化版传输状态持久化
    ├── build-debug/               # Debug 构建输出（.gitignore）
    └── build-release/             # Release 构建输出（.gitignore）
```

**注**：标记【共享】的组件从 libtraining.so 获取，ClientProject 不再维护副本。

## 🧩 类设计与阅读指南

### ServiceProject 类结构

#### 核心服务层

**1. TestServer** (继承 `FDBus::CBaseServer`)
- **功能**：FDBus 服务端主类，负责 IPC 通信的底层处理
- **职责**：
  - 接收客户端连接和请求
  - 路由方法调用到对应的 Handler
  - 管理订阅/广播机制
  - 集成 FileTransferHandler
  - **注册 TestServiceImpl 的数据变更回调（解耦设计）**
- **关键方法**：
  - `onInvoke()`: 处理客户端方法调用（分发到 HandleSetXxx/HandleGetXxx）
  - `onSubscribe()`: 处理客户端订阅请求
  - `BroadcastXxxChanged()`: 广播数据变更通知（通过回调触发）
  - `InitFileTransferHandler()`: 初始化文件传输模块
  - `HandleSendFile()`: 文件传输请求入口
- **文件**：`TestServer.h/cpp`

**2. TestServiceImpl** (实现 `ITestService` 接口)
- **功能**：业务逻辑实现层，处理具体的数据操作
- **职责**：
  - 实现 Set/Get 接口（SetBool, GetInt, SetStruct 等）
  - 调用 DataStorage 进行数据持久化
  - **通过回调机制触发数据变更通知（解耦设计）**
- **回调机制**：
  - 提供 `RegisterXxxChangedCallback()` 方法注册回调
  - Set 操作成功后自动调用回调函数
  - 不直接依赖 TestServer，实现完全解耦
- **关键特性**：
  - 无状态设计，所有数据通过 DataStorage 管理
  - 纯业务逻辑，不知道 IPC 层存在
- **文件**：`TestServiceImpl.h/cpp`

**3. DataStorage** (单例模式)
- **功能**：线程安全的内存数据存储
- **职责**：
  - 存储和管理所有类型的数据（bool, int, double, string, TestInfo）
  - 提供类型安全的 Get/Set 接口
  - 使用 `std::mutex` 保证线程安全
- **数据结构**：
  - **直接使用成员变量**：`m_bool_value`, `m_int_value`, `m_double_value`, `m_string_value`, `m_info_value`
  - 简单高效，适合单值存储场景（每种类型只存一个值）
  - 如需多值存储，可改为 `std::map<std::string, T>`
- **文件**：`DataStorage.h/cpp`

#### 文件传输模块

**4. FileTransferHandler**
- **功能**：文件传输服务端核心，处理文件接收和组装
- **职责**：
  - 管理传输会话（FileTransferSession）
  - 批量接收文件块（ReceiveBatch）
  - 检测传输完成并触发校验
  - MD5 校验和文件保存
- **架构特点**：
  - 无状态设计（服务重启后可恢复）
  - 支持幂等 StartSession
  - 乱序块接收和自动拼装
- **关键方法**：
  - `StartSession()`: 创建/复用传输会话（幂等）
  - `ReceiveBatch()`: 批量接收块（10240块/批）
  - `IsTransferComplete()`: 检查所有块是否接收完成
  - `CompleteTransfer()`: MD5校验并保存文件
- **文件**：`FileTransferHandler.h/cpp`

#### 工具类

**5. SharedMemory**
- **功能**：POSIX 共享内存封装（shm_open/mmap）
- **用途**：客户端和服务端之间的高速数据通道（10MB）
- **文件**：`SharedMemory.h/cpp`

**6. TransferJournal**
- **功能**：传输状态持久化（JSON格式）
- **用途**：记录断点续传信息（chunk_status, session_id, MD5）
- **文件**：`TransferJournal.h/cpp`

**7. MD5Util**
- **功能**：文件 MD5 计算（基于 OpenSSL）
- **用途**：文件完整性校验
- **文件**：`MD5Util.h/cpp`

**8. ServerConfig**
- **功能**：服务端配置加载器（yaml-cpp）
- **用途**：从 config.yaml 加载配置参数
- **文件**：`Config.h/cpp`

**9. LogUtil**
- **功能**：glog 日志初始化
- **用途**：统一日志配置（路径、级别、大小）
- **文件**：`LogUtil.h/cpp`

#### 接口与协议

**10. ITestService** (纯虚接口)
- **功能**：定义服务端对外提供的标准接口
- **方法**：SetBool, GetBool, SetInt, GetInt, SetFloat, GetFloat, SetDouble, GetDouble, SetString, GetString, SetStruct, GetStruct
- **文件**：`ITestService.h`

**11. ITestListener** (纯虚接口)
- **功能**：定义客户端事件监听器接口
- **方法**：OnBoolChanged, OnIntChanged, OnFloatChanged, OnDoubleChanged, OnStringChanged, OnStructChanged
- **文件**：`ITestListener.h`

**12. FDBusProtocol**
- **功能**：定义 FDBus 方法ID和广播ID
- **常量**：METHOD_SET_BOOL(1), BROADCAST_BOOL_CHANGED(50), METHOD_SEND_FILE(100) 等
- **文件**：`FDBusProtocol.h`

**13. TestDataTypes**
- **功能**：定义共享数据结构
- **结构**：TestInfo (name, age, score)
- **文件**：`TestDataTypes.h`

---

### ClientProject 类结构

#### 核心客户端层

**1. TestClient** (继承 `FDBus::CBaseClient`, 实现 `ITestService`)
- **功能**：FDBus 客户端主类，封装 IPC 通信
- **职责**：
  - 连接到服务端
  - 实现 ITestService 接口（转发调用到服务端）
  - 处理服务端广播（分发到 ITestListener）
  - 集成 FileTransferClient
- **关键方法**：
  - `invoke()`: 同步调用服务端方法
  - `onBroadcast()`: 接收服务端广播，分发到监听器
  - `RegisterListener()`: 注册事件监听器
  - `SendFile()`: 文件传输入口
- **文件**：`TestClient.h/cpp`

**2. TestListenerImpl** (实现 `ITestListener`)
- **功能**：事件监听器实现，处理服务端推送的数据变更通知
- **职责**：
  - 接收并显示数据变更广播
  - 格式化输出到控制台
- **特性**：
  - 彩色终端输出（📢 emoji + 颜色）
  - 结构化数据展示
- **文件**：`TestListenerImpl.h/cpp`

#### 文件传输模块

**3. FileTransferClient**
- **功能**：文件传输客户端核心，处理文件发送和断点续传
- **职责**：
  - 文件读取和 MD5 计算
  - 文件分块（1KB/块）
  - 批量传输（10240块/批，10MB）
  - 断点续传控制（基于 TransferJournal）
  - 进度跟踪
- **架构特点**：
  - 客户端主控模式（所有状态由客户端管理）
  - 支持自动续传检测
  - 异常处理（CTRL+C信号、服务端断线）
- **关键方法**：
  - `SendFile()`: 完整文件传输流程（支持断点续传）
  - `ResumeTransfer()`: 恢复未完成的传输
  - `GetIncompleteTransfers()`: 获取未完成传输列表
  - `SendChunk()`: 发送单个文件块（通过共享内存）
- **文件**：`FileTransferClient.h/cpp`

**4. ProgressBar**
- **功能**：终端进度条显示
- **特性**：
  - 实时进度百分比
  - 传输速度计算（MB/s）
  - ETA（预计剩余时间）
  - 可配置的刷新间隔
- **文件**：`ProgressBar.h/cpp`

#### 工具类

**5-9. 共享工具类**
- **SharedMemory**：与服务端共享（POSIX 共享内存）
- **TransferJournal**：与服务端共享（传输状态持久化）
- **MD5Util**：与服务端共享（MD5 计算）
- **ClientConfig**：客户端配置加载器
- **LogUtil**：与服务端共享（日志工具）
- **文件**：相应的 `.h/.cpp` 文件

#### 接口与协议

**10-13. 共享接口**
- **ITestService**：与服务端共享
- **ITestListener**：与服务端共享
- **FDBusProtocol**：与服务端共享
- **TestDataTypes**：与服务端共享

---

### 类继承关系图

```
FDBus Framework
├── CBaseServer (FDBus提供)
│   └── TestServer ──┬─> 持有 TestServiceImpl
│                    └─> 持有 FileTransferHandler
│
└── CBaseClient (FDBus提供)
    └── TestClient ──┬─> 实现 ITestService (转发调用)
                     ├─> 持有 TestListenerImpl
                     └─> 持有 FileTransferClient

接口层
├── ITestService (纯虚接口)
│   ├── TestServiceImpl (ServiceProject实现)
│   └── TestClient (ClientProject实现为代理)
│
└── ITestListener (纯虚接口)
    └── TestListenerImpl (ClientProject实现)

独立工具类 (无继承)
├── DataStorage (单例，ServiceProject专用)
├── FileTransferHandler (ServiceProject专用)
├── FileTransferClient (ClientProject专用)
├── ProgressBar (ClientProject专用)
├── SharedMemory (两端共享)
├── TransferJournal (两端共享)
├── MD5Util (两端共享)
├── ServerConfig / ClientConfig
└── LogUtil (两端共享)
```

---

### 🎯 推荐代码阅读顺序

#### 阶段 1：理解项目基础（入门）

**目标**：理解项目的整体通信架构和基础 IPC 功能

1. **接口定义**（先看接口，理解"做什么"）
   - `ITestService.h` - 服务提供的功能
   - `ITestListener.h` - 客户端监听的事件
   - `FDBusProtocol.h` - 方法ID和广播ID定义
   - `TestDataTypes.h` - 共享数据结构

2. **数据存储**（理解数据如何管理）
   - `DataStorage.h/cpp` - 单例模式、线程安全、键值存储

3. **服务端实现**（理解"怎么做"）
   - `TestServiceImpl.h/cpp` - 业务逻辑实现
   - `TestServer.h/cpp` - FDBus 服务端集成，重点看：
     - `onInvoke()` 方法路由
     - `onSubscribe()` 订阅处理
     - 广播触发机制

4. **客户端实现**
   - `TestClient.h/cpp` - FDBus 客户端集成，重点看：
     - `invoke()` 同步调用
     - `onBroadcast()` 广播接收和分发
   - `TestListenerImpl.h/cpp` - 事件监听器实现

5. **主程序入口**
   - `ServerMain.cpp` - 服务端启动流程
   - `ClientMain.cpp` - 客户端菜单和交互逻辑

**阶段性验证**：此时你应该能够理解基础的 Set/Get 和广播机制如何工作。

---

#### 阶段 2：深入文件传输（进阶）

**目标**：理解高性能文件传输和断点续传机制

6. **配置系统**（理解参数配置）
   - `config.yaml` - 查看文件传输配置参数
   - `Config.h/cpp` - ServerConfig 和 ClientConfig 实现

7. **共享工具类**（理解基础设施）
   - `SharedMemory.h/cpp` - POSIX 共享内存（重点理解客户端和服务端如何共享数据）
   - `MD5Util.h/cpp` - 文件校验（OpenSSL MD5）
   - `TransferJournal.h/cpp` - JSON 格式的断点续传日志

8. **服务端文件传输**
   - `FileTransferHandler.h/cpp` - **核心类**，重点理解：
     - `StartSession()` 幂等设计
     - `ReceiveBatch()` 批量接收（性能关键）
     - `IsTransferComplete()` 完成检测
     - `CompleteTransfer()` MD5校验和保存
   - `TestServer::HandleSendFile()` - 文件传输请求的入口

9. **客户端文件传输架构**
   - `TestClient.h/cpp` - **对外接口**，理解：
     - `SendFile(unsigned char*, size_t)` - ITestService 接口实现（符合文档要求）
     - 使用 `reinterpret_cast` 将文件路径字符串转换为 `unsigned char*`
     - 内部集成 FileTransferClient 处理实际传输逻辑
   - `FileTransferClient.h/cpp` - **内部组件**（通过 TestClient 封装），重点理解：
     - `SendFile()` 完整传输流程
     - 断点续传逻辑（加载 journal → 跳过已完成块）
     - 批量发送优化（10240块/批）
     - 异常处理（信号、断线）
   - `ProgressBar.h/cpp` - 进度显示（可选）

10. **完整流程跟踪**（综合理解）
    - 在 `ClientMain.cpp` 中找到命令 11（发送文件）
    - **关键**：通过 `reinterpret_cast` 将文件路径传递给 ITestService 接口
    - 跟踪调用链：
      ```
      ClientMain (命令11)
        → client.SendFile(reinterpret_cast<unsigned char*>(path.c_str()), path.size())
          → TestClient::SendFile(unsigned char*, size_t)  ← ITestService 接口
            → 解析为文件路径字符串 (reinterpret_cast)
            → FileTransferClient::SendFile(file_path, resume=true)  ← 内部组件
              → 计算MD5
              → 加载Journal（检查续传）
              → 循环发送批次
                → SharedMemory::Write() (写入共享内存)
                → SendChunk() → TestClient::SendFile(metadata_buf, size)  ← IPC 层
                  → TestServer::HandleSendFile()
                    → FileTransferHandler::ReceiveBatch()
                      → 检查完成 → CompleteTransfer()
              → 删除Journal
      ```
    - **设计要点**：
      - 符合文档接口：`virtual bool SendFile(unsigned char* file_buf, size_t file_size) = 0;`
      - FileTransferClient 作为 TestClient 的私有成员，对外透明
      - 架构统一：所有接口通过 TestClient 暴露

**阶段性验证**：此时你应该能够理解整个文件传输的流程，包括性能优化点和断点续传机制。

---

#### 阶段 3：性能优化与测试（高级）

**目标**：理解性能瓶颈和优化手段

11. **性能分析**
    - 阅读 README.md 中的"性能指标"部分
    - 理解为什么批量传输（batch_size）能提升性能
    - 理解为什么移除热路径日志能提升性能（fsync 问题）

12. **单元测试**（理解如何测试）
    - `ServiceProject/Tests/test_data_storage.cpp` - DataStorage 测试
    - `ServiceProject/Tests/test_service_impl.cpp` - TestServiceImpl 测试

13. **日志和调试**
    - `LogUtil.h/cpp` - glog 配置
    - 使用 VS Code 调试配置（`.vscode/launch.json`）
    - 使用 GDB 调试（参考 README 的 GDB 指南）

---

### 💡 关键设计模式

| 模式 | 应用位置 | 目的 |
|------|---------|------|
| **单例模式** | DataStorage | 全局唯一的数据存储实例 |
| **接口分离** | ITestService / ITestListener | 解耦接口定义和实现 |
| **代理模式** | TestClient (实现 ITestService) | 将本地调用转发到远程服务 |
| **观察者模式** | 广播机制 (Server → Listener) | 数据变更自动通知所有订阅者 |
| **策略模式** | FileTransferClient 断点续传 | 支持多种传输策略（新传输 vs 续传） |
| **无状态设计** | FileTransferHandler | 服务端重启后可恢复（幂等 StartSession） |
| **批量处理** | ReceiveBatch / SendBatch | 减少 IPC 调用次数，提升性能 |

---

### 📚 进一步学习建议

1. **FDBus 框架学习**
   - 理解 `CBaseServer::onInvoke()` 和 `CBaseClient::invoke()` 的工作原理
   - 学习 FDBus 的订阅/广播机制
   - 参考 FDBus 官方文档和示例

2. **共享内存原理**
   - 学习 POSIX 共享内存 API (`shm_open`, `mmap`, `shm_unlink`)
   - 理解进程间如何通过共享内存通信
   - 理解共享内存的优势（零拷贝）

3. **性能优化技巧**
   - 理解批量处理的重要性
   - 学习如何定位性能瓶颈（profiling）
   - 理解日志和 I/O 对性能的影响

4. **构建和调试**
   - 熟悉 CMake 构建系统
   - 掌握 GDB 调试技巧
   - 使用 VS Code 调试配置进行断点调试

---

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

# 文件传输配置
file_transfer:
  shared_memory:
    name: "/fdbus_file_transfer"       # 共享内存名称
    chunk_size: 1024                   # 块大小（字节），固定 1KB
    batch_size: 10240                  # 批量大小（10240块 = 10MB）
  server:
    save_dir: "/home/linux/dbus_exercise_huduo/received_files"  # 接收文件保存目录
  client:
    journal_file: "/home/linux/.fdbus_transfer_journal.json"    # 断点续传日志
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

## 🔨 构建系统

项目采用 **CMake** 构建系统，分别为 ServiceProject 和 ClientProject 提供独立的 CMakeLists.txt 配置文件。

### 📜 一键构建脚本

为简化开发流程，项目提供了自动化构建脚本：

#### build.sh - 构建脚本

自动编译 ServiceProject 和 ClientProject，支持 Debug 和 Release 模式。

**使用方法**：
```bash
# Debug 模式（默认）- 包含调试符号，可用 gdb 调试
./scripts/build.sh
# 或
./scripts/build.sh Debug

# Release 模式 - 优化性能，去除符号
./scripts/build.sh Release
```

**构建产物**：
- **Debug 模式**：
  - `ServiceProject/build-debug/server`
  - `ServiceProject/build-debug/libtraining.so`
  - `ServiceProject/build-debug/test_*`（单元测试）
  - `ClientProject/build-debug/client`
  
- **Release 模式**：
  - `ServiceProject/build-release/server`
  - `ServiceProject/build-release/libtraining.so`
  - `ClientProject/build-release/client`

**特性**：
- ✅ 自动创建构建目录（build-debug / build-release）
- ✅ 并行编译（使用所有 CPU 核心 `-j$(nproc)`）
- ✅ Release 模式自动 strip 符号（减小二进制大小）
- ✅ 彩色输出，清晰显示构建进度
- ✅ 错误自动停止，返回非零退出码

####clean.sh - 清理脚本

清理所有构建目录和临时文件。

```bash
./scripts/clean.sh
```

**清理内容**：
- `ServiceProject/build*` 目录
- `ClientProject/build*` 目录
- `*.o` 对象文件
- `CMakeCache.txt` 缓存文件

#### demo_itestservice.sh - ITestService 接口演示脚本

使用 tmux 多窗格环境演示 ITestService 的 Set/Get 接口和广播机制。

```bash
./scripts/demo_itestservice.sh
```

**演示场景**：
- 🔹 **Set/Get 接口演示**：Client 1 调用所有 Set/Get 方法
- 🔹 **实时广播演示**：Client 2 实时接收 Client 1 的 Set 操作广播
- 🔹 **广播缓存演示**：Client 3 延迟启动，接收历史广播缓存

**Tmux 布局（2×2 四窗格）**：
```
┌─────────────────────┬─────────────────────┐
│   Pane 0            │   Pane 1            │
│   Client 1          │   Client 2          │
│   (主操作)          │   (实时接收广播)    │
├─────────────────────┼─────────────────────┤
│   Pane 2            │   Pane 3            │
│   Client 3          │   日志监控          │
│   (广播缓存演示)    │   (Server 日志)     │
└─────────────────────┴─────────────────────┘
```

**执行时序**：
```
T=0s   ├─ name_server 启动 (后台)
T=1s   ├─ server 启动 (后台)
T=3s   ├─ Client 2 启动并开始监听 ✅
       │  👂 准备接收实时广播
T=7s   ├─ Client 1 启动并执行操作
       │  ├─ Get Bool/Int/Double/String/TestInfo (读取当前值)
       │  └─ Set Bool/Int/Double/String/TestInfo (设置新值)
       │     └─> 📡 广播发送到所有已连接客户端
       │          └─> 💚 Client 2 实时接收显示 ✅
T=17s  └─ Client 3 启动 (Client 1 完成所有操作后)
          └─> 📦 立即接收所有历史广播缓存 ✅
```

**Tmux 操作快捷键**（前缀键：Ctrl+a）：

| 操作 | 快捷键 |
|------|--------|
| 切换窗格 | \`Ctrl+a\` + \`h/j/k/l\`（左/下/上/右）|
| 切换窗格 | \`Ctrl+a\` + 方向键 |
| 分离会话 | \`Ctrl+a\` + \`d\` |
| 滚动查看 | \`Ctrl+a\` + \`[\`，然后方向键/PageUp/PageDown |

**演示退出**：
1. 在各 Client 窗格输入 \`0\` 退出客户端
2. 按 \`Ctrl+a\` + \`d\` 分离会话
3. 清理进程：\`pkill -f name_server && pkill -f server\`

### �� Debug vs Release 对比

| 特性 | Debug 模式 | Release 模式 |
|------|-----------|--------------|
| **编译选项** | `-g -O0 -Wall -Wno-unused-parameter` | `-O3 -DNDEBUG` |
| **调试符号** | ✅ 包含（with debug_info） | ❌ 去除（stripped） |
| **代码优化** | ❌ 禁用（O0） | ✅ 高度优化（O3） |
| **执行速度** | 较慢 | 快 3-10 倍 |
| **文件大小** | server: 344K<br>client: 4.4M<br>libtraining.so: 4.9M | server: 27K<br>client: 315K<br>libtraining.so: 325K |
| **可调试性** | ✅ 完全支持 gdb/VS Code 调试 | ❌ 困难 |
| **警告检查** | ✅ 启用（-Wall） | 仅必要警告 |
| **适用场景** | **开发、测试、调试** | **生产部署** |

### 🔧 手动编译（高级用法）

#### 编译 ServiceProject

```bash
cd ServiceProject
mkdir -p build-debug && cd build-debug
cmake -DCMAKE_BUILD_TYPE=Debug ..
make -j$(nproc)
```

#### 编译 ClientProject

```bash
cd ClientProject
mkdir -p build-debug && cd build-debug
cmake -DCMAKE_BUILD_TYPE=Debug ..
make -j$(nproc)
```

#### 运行单元测试

```bash
cd ServiceProject/build-debug
ctest --output-on-failure
# 或单独运行
./test_data_storage
./test_service_impl
```

### 🐞 VS Code 开发环境配置详解

项目提供完整的 VS Code 配置，包含调试、构建、编辑器设置，开箱即用。

#### 📁 .vscode 目录概述

`.vscode` 是 VS Code 的**项目级配置目录**，包含：
- **launch.json** - 调试配置（如何启动和调试程序）
- **tasks.json** - 构建任务（如何编译代码）
- **settings.json** - 编辑器设置（代码格式、文件关联等）

这些配置可在团队中共享，确保统一的开发环境。

---

#### 🐛 launch.json - 调试配置

定义如何**启动和调试**程序。按 `F5` 启动调试会话。

##### 4种调试配置

**1. Debug Server** (启动调试模式)
```json
{
    "name": "Debug Server",
    "type": "cppdbg",
    "request": "launch",              // ⭐ launch = 启动新进程
    "program": ".../server",
    "preLaunchTask": "Build Debug (All)",  // 调试前自动编译
    "environment": [
        {"name": "FDBUS_CONFIG_PATH", "value": ".../config.yaml"}
    ]
}
```
- **作用**：从头启动 server 并调试
- **使用场景**：调试启动逻辑、初始化代码
- **快捷键**：F5

**2. Debug Client** (启动调试模式)
- 与 Debug Server 类似，但调试 client 程序
- 可同时运行两个调试会话（先启动 server，再启动 client）

**3. Attach to Server** (附加调试模式) ⭐ 重点
```json
{
    "name": "Attach to Server",
    "type": "cppdbg",
    "request": "attach",              // ⭐ attach = 附加到已运行进程
    "processId": "${command:pickProcess}"  // 让用户选择进程ID
}
```
- **作用**：附加到**已经在运行**的 server 进程
- **工作流程**：
  1. Server 已在终端运行（或作为服务运行）
  2. 选择"Attach to Server"配置
  3. VS Code 弹出进程选择器
  4. 选择 server 进程（搜索"server"）
  5. GDB 附加，**不会重启进程**
- **使用场景**：
  - ✅ 调试运行中的程序（不想重启）
  - ✅ 调试长时间运行的服务
  - ✅ 调试特定状态下的代码（如 server 已接收多次请求后）
  - ✅ 问题重现（server 出现 Bug，保持当前状态调试）

**4. Attach to Client** (附加调试模式)
- 与 Attach to Server 相同，但附加到 client 进程

##### Launch vs Attach 对比

| 特性 | Launch (启动) | Attach (附加) |
|------|--------------|--------------|
| 进程 | 启动新进程 | 附加到已运行进程 |
| 初始化代码 | ✅ 可调试 | ❌ 已执行过 |
| 进程状态 | 全新开始 | 保持当前状态 |
| 使用场景 | 从头调试 | 调试运行中问题 |
| 调试结束 | 停止进程 | 可分离（进程继续运行） |

##### 实际示例：Attach 模式

```bash
# 场景：Server 运行后出现内存泄漏

# 终端1：Server 已在运行
$ ./ServiceProject/build-debug/server
[INFO] Server is ready...

# VS Code：
# 1. 打开可疑源文件，设置断点
# 2. F5 → 选择 "Attach to Server"
# 3. 选择进程 ID（12345 server）
# 4. 触发问题路径 → 断点命中
# 5. 查看调用栈、变量、内存
# 6. 分离（Detach）或停止
```

---

#### 🔨 tasks.json - 构建任务

定义**构建任务**，可通过 `Ctrl+Shift+B` 快速执行。

##### 6个构建任务

**1. Build Debug (All)** - 默认构建任务 ⭐
```json
{
    "label": "Build Debug (All)",
    "command": "${workspaceFolder}/scripts/build.sh",
    "args": ["Debug"],
    "group": {
        "kind": "build",
        "isDefault": true      // 默认任务（Ctrl+Shift+B）
    },
    "problemMatcher": "$gcc"   // 解析 GCC 编译错误
}
```
- **作用**：编译 ServiceProject 和 ClientProject（Debug 模式）
- **快捷键**：`Ctrl+Shift+B`
- **自动触发**：作为 `preLaunchTask` 在调试前自动执行
- **错误处理**：编译错误显示在"问题"面板，点击跳转

**2. Build Release (All)**
- 构建 Release 版本（优化、去除符号）

**3. Clean All**
- 删除所有构建产物（`build-debug/`, `build-release/` 等）

**4. Build Service (Debug)**
- 仅构建 ServiceProject（适合只修改 server 代码）

**5. Build Client (Debug)**
- 仅构建 ClientProject（适合只修改 client 代码）

**6. Run Tests**
```json
{
    "label": "Run Tests",
    "command": "cd .../ServiceProject/build-debug && ctest --output-on-failure",
    "group": "test"
}
```
- 运行单元测试（`test_data_storage`, `test_service_impl`）

---

#### ⚙️ settings.json - 编辑器设置

配置 VS Code 编辑器的**项目级行为**。

##### 当前配置

```json
{
    "files.associations": {
        "*.h": "cpp"    // .h 文件识别为 C++（启用 C++17 特性）
    }
}
```

##### 推荐的额外配置

```json
{
    // C++ 标准和格式化
    "C_Cpp.default.cppStandard": "c++17",
    "C_Cpp.clang_format_style": "Google",
    
    // 排除文件（提高性能）
    "files.exclude": {
        "**/build-*": true,
        "**/*.o": true
    },
    
    // 编辑器行为
    "editor.formatOnSave": true,
    "editor.tabSize": 4,
    "editor.insertSpaces": true
}
```

---

#### 🔄 协同工作流程

##### 典型开发调试流程

```
1. 修改代码（TestServer.cpp）
   ↓
2. Ctrl+Shift+B（自动构建）
   → tasks.json: "Build Debug (All)"
   → 执行 ./scripts/build.sh Debug
   → 编译成功
   ↓
3. F5（启动调试）
   → launch.json: "Debug Server"
   → preLaunchTask: 自动构建（如有改动）
   → 启动 server 并附加 GDB
   ↓
4. 设置断点 → 单步执行 → 查看变量
   ↓
5. Shift+F5（停止调试）
```

##### Attach 模式的典型场景

```
场景：Server 运行中出现 Bug

终端1: $ ./ServiceProject/build-debug/server
       [INFO] Server is ready...

终端2: $ ./ClientProject/build-debug/client
       触发 Bug

VS Code:
1. 打开可疑源文件，设置断点
2. F5 → "Attach to Server" → 选择进程
3. 终端2 再次触发 → VS Code 断点命中
4. 查看调用栈、变量、内存 → 找到原因
5. Detach（进程继续运行）
```

---

#### 💡 VS Code 调试技巧

##### 快捷键速查

| 快捷键 | 功能 |
|--------|------|
| `F5` | 开始调试 |
| `Ctrl+Shift+B` | 运行默认构建任务 |
| `Ctrl+Shift+D` | 打开调试面板 |
| `F9` | 切换断点 |
| `F10` | 单步跳过（Step Over） |
| `F11` | 单步进入（Step Into） |
| `Shift+F11` | 跳出函数（Step Out） |
| `Shift+F5` | 停止调试 |

##### 断点类型

- **普通断点**（F9）：命中时暂停
- **条件断点**：右键断点 → 编辑断点 → 设置条件表达式
  ```cpp
  // 例如：只在 i > 100 时暂停
  i > 100
  ```
- **日志断点**：命中时输出消息，不暂停执行
  ```cpp
  // 例如：输出变量值
  Value of x: {x}, count: {count}
  ```

##### 查看变量的方法

1. **悬停查看**：鼠标悬停在变量上
2. **变量面板**：左侧调试面板的"变量"区域
3. **监视表达式**：添加自定义表达式（如 `arr[i]`, `obj->member`）
4. **调试控制台**：输入 GDB 命令
   ```
   print variable_name
   print *pointer
   info locals
   ```

##### 多进程调试

可创建**复合配置**，同时启动 server 和 client：

```json
{
    "compounds": [
        {
            "name": "Debug Server & Client",
            "configurations": ["Debug Server", "Debug Client"],
            "stopAll": true
        }
    ]
}
```

---

#### 📚 配置文件关键字段说明

##### launch.json 字段

| 字段 | 说明 |
|------|------|
| `name` | 调试配置名称（显示在下拉菜单） |
| `type` | 调试器类型（`cppdbg` = C++） |
| `request` | `launch`（启动）或 `attach`（附加） |
| `program` | 可执行文件路径 |
| `args` | 命令行参数（数组） |
| `cwd` | 工作目录 |
| `environment` | 环境变量（数组） |
| `stopAtEntry` | 是否在 main 入口暂停 |
| `preLaunchTask` | 启动前执行的任务（通常是编译） |
| `processId` | 附加模式的进程ID（`${command:pickProcess}` = 用户选择） |
| `MIMode` | 底层调试器（`gdb` 或 `lldb`） |

##### tasks.json 字段

| 字段 | 说明 |
|------|------|
| `label` | 任务名称 |
| `type` | 任务类型（`shell` = shell 命令） |
| `command` | 要执行的命令 |
| `args` | 命令参数（数组） |
| `group.kind` | 任务分类（`build`, `test`） |
| `group.isDefault` | 是否为默认任务 |
| `problemMatcher` | 错误匹配器（`$gcc` = 解析 GCC 错误） |

### 🔍 GDB 调试指南

#### 基础调试命令

```bash
# 1. 确保使用 Debug 模式编译
./scripts/build.sh Debug

# 2. 启动 GDB 调试
gdb ServiceProject/build-debug/server
# 或
gdb ClientProject/build-debug/client
```

#### 常用 GDB 命令

```bash
# 设置断点
(gdb) break main                           # 在 main 函数设置断点
(gdb) break TestServer.cpp:50              # 在文件第50行设置断点
(gdb) break FileTransferHandler::SendFile  # 在成员函数设置断点

# 运行程序
(gdb) run                          # 开始运行
(gdb) run arg1 arg2                # 带参数运行

# 单步执行
(gdb) step                         # 单步进入（进入函数内部）
(gdb) next                         # 单步跳过（不进入函数）
(gdb) finish                       # 执行完当前函数

# 查看变量
(gdb) print variable_name          # 打印变量值
(gdb) print *pointer               # 打印指针指向的值
(gdb) display variable_name        # 每次停止时自动显示变量

# 查看调用栈
(gdb) backtrace                    # 查看完整调用栈
(gdb) frame 2                      # 切换到栈帧2
(gdb) info locals                  # 查看局部变量

# 继续执行
(gdb) continue                     # 继续到下一个断点
(gdb) quit                         # 退出 GDB
```

### 📊 构建性能参考

使用并行编译（`make -j$(nproc)`）在典型开发机器上的构建时间：

| 模式 | ServiceProject | ClientProject | 总时间 |
|------|----------------|---------------|--------|
| Debug | ~10s | ~8s | ~18s |
| Release | ~12s | ~9s | ~21s |
| Clean Build | ~15s | ~12s | ~27s |

*注：时间因机器配置而异*

### 🚀 快速开发流程

```bash
# 1. 清理旧构建
./scripts/clean.sh

# 2. Debug 模式编译
./scripts/build.sh Debug

# 3. 启动 name_server（终端1）
cd /home/linux/software/fdbus/build && ./name_server

# 4. 启动 server（终端2）
./ServiceProject/build-debug/server

# 5. 启动 client（终端3）
./ClientProject/build-debug/client

# 或使用 VS Code 按 F5 直接调试
```


## � 编译与运行

### 前置依赖

确保系统已安装以下依赖：

```bash
# Ubuntu/Debian
sudo apt-get install -y cmake g++ libgoogle-glog-dev libgtest-dev libyaml-cpp-dev libssl-dev

# CentOS/RHEL
sudo yum install -y cmake gcc-c++ glog-devel gtest-devel yaml-cpp-devel openssl-devel
```

**FDBus 安装**：参考项目文档或使用系统包管理器安装。

### Debug 模式编译（默认）

Debug 模式支持 gdb 调试，包含符号信息：

```bash
# 1. 编译服务端（Debug）
cd ServiceProject
mkdir -p build && cd build
cmake ..
make -j$(nproc)

# 产出物：
# - server (可执行文件，支持 gdb 调试)
# - libtraining.so (动态库)
# - test_data_storage, test_service_impl (单元测试)

# 2. 编译客户端（Debug）
cd ../../ClientProject
mkdir -p build && cd build
cmake ..
make -j$(nproc)

# 产出物：
# - client (可执行文件，支持 gdb 调试)
```

### Release 模式编译

Release 模式移除符号信息，优化性能，减小体积：

```bash
# 1. 编译服务端（Release）
cd ServiceProject
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)

# 可选：strip 进一步减小体积
strip server libtraining.so

# 2. 编译客户端（Release）
cd ../../ClientProject
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)

# 可选：strip 进一步减小体积
strip client
```

**体积对比**：
- Debug 模式：server ~2.5MB, client ~1.5MB（包含符号）
- Release 模式：server ~800KB, client ~600KB（strip 后）

### 运行服务

**1. 启动服务端**

```bash
cd ServiceProject/build
./server

# 输出示例：
# [ServerConfig] Loaded configuration from: /home/linux/dbus_exercise_huduo/config.yaml
# I1217 10:55:23.123456  1234 ServerMain.cpp:28] [ServerMain] ========== Server Starting ==========
# I1217 10:55:23.123457  1234 ServerMain.cpp:29] [ServerMain] Service Name: TestService
# I1217 10:55:23.123458  1234 ServerMain.cpp:30] [ServerMain] Log Path: /home/linux/dbus_exercise_huduo/log/server
# Server is running. Press Ctrl+C to stop.
```

**2. 启动客户端**

在另一个终端：

```bash
cd ClientProject/build
./client

# 输出示例：
# [ClientConfig] Loaded configuration from: /home/linux/dbus_exercise_huduo/config.yaml
# Waiting for connection to server...
# ✅ Connected to server successfully!
# 
# ========== Test Client Menu ==========
# Set Operations:
#   1. Set Bool
#   2. Set Int
#   ...
```

**3. 运行单元测试**

```bash
cd ServiceProject/build
./test_data_storage    # 运行 DataStorage 测试
./test_service_impl    # 运行 TestServiceImpl 测试
```

### 调试模式

使用 gdb 调试（需 Debug 编译）：

```bash
# 调试服务端
cd ServiceProject/build
gdb ./server

# gdb 命令：
(gdb) break ServerMain.cpp:50    # 设置断点
(gdb) run                         # 运行
(gdb) bt                          # 查看堆栈
(gdb) p variable_name             # 打印变量

# 调试客户端
cd ClientProject/build
gdb ./client
```

### 清理编译产物

```bash
# 清理服务端
cd ServiceProject/build
make clean
# 或完全删除
cd .. && rm -rf build

# 清理客户端
cd ClientProject/build
make clean
# 或完全删除
cd .. && rm -rf build
```

## �🔧 核心功能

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

### 4. 文件传输功能 ✨NEW (Phase 5 完成)

基于 POSIX 共享内存和 FDBus IPC 实现的高性能文件传输系统，支持大文件传输和断点续传。

#### 核心特性
- **批量传输优化**：支持可配置的 batch_size（默认10240块/批，10MB），减少IPC调用次数
- **高性能传输**：100MB文件传输速度达到 40-60 MB/s（批量优化后）
- **固定1KB块大小**：chunk_size = 1024 字节，符合项目规范
- **MD5完整性校验**：使用 OpenSSL MD5 算法验证文件完整性，服务端自动校验
- **断点续传 (Resume Transfer)**：支持客户端中断、服务端重启等场景的续传
  - 客户端维护 journal（JSON格式），记录每个块的传输状态
  - 服务端无状态设计，支持幂等 StartSession
  - 智能续传：只传输未完成的块，避免重复传输
- **优雅退出**：
  - 支持 CTRL+C 信号处理，自动保存传输进度
  - 服务端断线时自动触发 journal 保存（atexit 机制）
  - 只保存未完成的传输，完成后自动清理 journal
- **进度跟踪**：实时显示传输进度、速度和预计剩余时间（性能优化后已禁用实时更新）

#### 性能指标

| 场景 | 传输速度 | IPC调用次数 (100MB) | 优化方式 |
|------|---------|-------------------|---------|
| 初始实现 | 3 B/s | 102,400次 | 每块一次IPC |
| batch_size=1024 | 30-40 KB/s | 100次 | 批量IPC + 移除LOG |
| 最终优化 | **40-60 MB/s** | 10次 (batch_size=10240) | + 移除进度条实时更新 |

**性能瓶颈分析**：
- LOG(INFO) 调用导致 fsync() 系统调用，严重影响性能
- 进度条频繁更新（每块一次）导致终端 I/O 开销
- 解决方案：禁用热路径日志，禁用进度条实时更新

#### 断点续传架构

**客户端主控模式**：
- Journal 文件：`~/.fdbus_transfer_journal.json`
- 记录内容：session_id, file_path, file_md5, chunk_status[], completed_chunks
- 保存时机：
  - 传输完成时自动删除记录（DeleteRecord）
  - 异常退出时保存未完成记录（atexit + ForceSave）
  - CTRL+C 信号触发保存
  - 服务端断线触发保存（onOffline → std::exit(0)）

**服务端无状态设计**：
- 不持久化任何传输状态（内存中维护 session）
- StartSession 支持幂等：相同参数重复调用返回成功
- 支持乱序接收：任意顺序接收块，服务端自动拼装
- 完成检查：所有块接收完成后自动触发 MD5 校验和保存

**续传流程**：
```
1. 客户端启动 → 加载 journal
2. 检测到未完成传输 → 显示列表
3. 用户选择续传 → 读取 chunk_status
4. 调用 SendFile(file_path, resume=true)
5. 服务端 StartSession (幂等) → 创建/复用 session
6. 只传输 chunk_status[i] == false 的块
7. 服务端检测所有块完成 → MD5校验 → 保存文件
8. 客户端接收成功 → 删除 journal 记录
```

#### 接口定义

```cpp
// 客户端接口（FileTransferClient）
bool SendFile(const std::string& file_path, bool resume = true);
bool ResumeTransfer(const std::string& session_id);
std::vector<FileTransferRecord> GetIncompleteTransfers();

// 服务端接口（通过 FDBus IPC，METHOD_SEND_FILE = 100）
// 客户端调用：TestClient::SendFile(metadata_buffer, size)
// 服务端处理：TestServer::HandleSendFile() → FileTransferHandler::ReceiveBatch()
```

#### 架构设计

**服务端组件**（无状态）：
- `FileTransferHandler`: 文件块接收、组装、MD5校验、保存
  - `StartSession()`: 幂等创建/复用会话
  - `ReceiveBatch()`: 批量接收块，更新 chunk_status
  - `IsTransferComplete()`: 检查所有块是否接收完成
  - `CompleteTransfer()`: MD5校验并保存文件
- `SharedMemory`: POSIX共享内存封装（`shm_open/mmap`）
- `MD5Util`: OpenSSL MD5 计算工具

**客户端组件**（状态持久化）：
- `FileTransferClient`: 文件读取、分块、批量传输、断点续传控制
  - 支持自动续传检测（根据 file_path + MD5 匹配）
  - 维护 session_id 一致性（续传时复用原 session_id）
- `TransferJournal`: JSON格式传输日志
  - AddRecord/UpdateRecord: 标记 dirty，延迟写入
  - DeleteRecord: 传输完成时立即保存并清理
  - ForceSave: atexit 时保存未完成记录，完成的不保存
- `SharedMemory`: 与服务端共享的内存区域（10MB，可配置）

#### 文件传输启动流程

##### Client 端初始化（ClientMain.cpp）

```
1. ClientConfig 加载配置
   ↓
2. FileTransferClient 初始化
   - 参数：shm_name, chunk_size, journal_file
   - 加载传输日志：TransferJournal::Load()
   - 创建共享内存：SharedMemory::Create("/fdbus_file_transfer", 1024)
   ↓
3. 检查未完成传输（Phase 3: 断点续传）
   - GetIncompleteTransfers()
   - 如果有未完成传输，显示提示信息
   - 格式："⚠️ Found N incomplete file transfer(s)"
   ↓
4. 进入命令循环
   - 显示菜单（包含文件传输命令 11/12/13）
   - 等待用户输入
```

##### Server 端初始化（ServerMain.cpp）

```
1. ServerConfig 加载配置
   ↓
2. TestServer 创建和初始化
   ↓
3. FileTransferHandler 初始化
   - server.InitFileTransferHandler(save_dir, shm_name, chunk_size)
   - 参数从配置文件读取：
     * save_dir: file_transfer.server.save_dir
     * shm_name: file_transfer.shared_memory.name
     * chunk_size: file_transfer.shared_memory.chunk_size
   - 创建保存目录：mkdir -p save_dir
   ↓
4. TestServer 绑定服务
   - server.bind("svc://TestService")
   - HandleSendFile() 已注册处理 METHOD_SEND_FILE
   ↓
5. 等待客户端连接和文件传输请求
```

#### 完整传输流程（带时序）

##### 场景 1：首次传输新文件（2.5 MB 文件，共 2560 块）

```
┌──────────────┐              ┌───────────────┐              ┌──────────────┐
│    Client    │              │ SharedMemory  │              │    Server    │
│  (进程 A)     │              │   (内核态)     │              │  (进程 B)     │
└──────────────┘              └───────────────┘              └──────────────┘
       │                              │                              │
       │ 用户输入：命令 11，文件路径   │                              │
       │                              │                              │
═══════╪══════════════════════════════╪══════════════════════════════╪═══════
阶段1: │ 文件准备和元数据计算         │                              │
═══════╪══════════════════════════════╪══════════════════════════════╪═══════
       │                              │                              │
       ├─ 1. ReadFile()               │                              │
       │    读取文件到内存缓冲区        │                              │
       │    buffer[2621440 bytes]     │                              │
       │                              │                              │
       ├─ 2. MD5Util::CalculateBufferMD5()                          │
       │    计算文件 MD5               │                              │
       │    结果: "a1b2c3d4e5..."     │                              │
       │                              │                              │
       ├─ 3. 计算分块信息              │                              │
       │    total_chunks = 2560       │                              │
       │    chunk_size = 1024         │                              │
       │                              │                              │
       ├─ 4. GenerateSessionId()      │                              │
       │    生成会话ID: "1702800000_1234"                           │
       │                              │                              │
       ├─ 5. 创建 FileTransferRecord  │                              │
       │    session_id: "1702800000_1234"                           │
       │    file_md5: "a1b2c3d4e5..."│                              │
       │    total_chunks: 2560        │                              │
       │    chunk_status: [false × 2560]                            │
       │    status: PENDING           │                              │
       │                              │                              │
       ├─ 6. TransferJournal::AddRecord()                           │
       │    保存到: ~/.fdbus_transfer_journal.json                  │
       │                              │                              │
       ├─ 7. 更新状态为 IN_PROGRESS   │                              │
       │    TransferJournal::UpdateRecord()                         │
       │                              │                              │
       ├─ 8. 创建进度条                │                              │
       │    ProgressBar progress(2560, "Sending file.bin")          │
       │                              │                              │
═══════╪══════════════════════════════╪══════════════════════════════╪═══════
阶段2: │ 分块传输循环（第 0 块）       │                              │
═══════╪══════════════════════════════╪══════════════════════════════╪═══════
       │                              │                              │
       ├─ 9. SendChunk(0, data, 1024)│                              │
       │                              │                              │
       │    ├─ 写入共享内存            │                              │
       │    │  SharedMemory::Write()  │                              │
       ├────┼─────────────────────────>│                              │
       │    │  写入块0数据[1024字节]   │                              │
       │    │  offset=0                │                              │
       │    │                         │                              │
       │    └─ 调用 FDBus IPC         │                              │
       │       TestClient::SendFile() │                              │
       ├────┼──────────────────────────┼─────────────────────────────>│
       │    │  MethodId: METHOD_SEND_FILE (100)                      │
       │    │  Payload: [原始二进制数据]│                              │
       │    │                         │                              │
       │    │                         │                              │
       │    │                         │    TestServer::onInvoke()    │
       │    │                         │    ↓                         │
       │    │                         │    TestServer::HandleSendFile()
       │    │                         │    ↓                         │
       │    │                         │    接收 file_buf + file_size │
       │    │                         │    ↓                         │
       │    │                         │    （简化版：直接返回成功）    │
       │    │                         │    ↓                         │
       │    │  Reply: [true]          │    msg->reply()              │
       │◀───┼──────────────────────────┼──────────────────────────────┤
       │    │                         │                              │
       │    └─ 更新传输日志            │                              │
       │       chunk_status[0] = true│                              │
       │       completed_chunks = 1  │                              │
       │       TransferJournal::UpdateRecord()                      │
       │                              │                              │
       ├─ 10. 更新进度条               │                              │
       │      progress.Increment()    │                              │
       │      显示：[█░░░░░░░] 0% (1/2560) | Speed: 2.5 MB/s | ETA: 10s
       │                              │                              │
═══════╪══════════════════════════════╪══════════════════════════════╪═══════
阶段3: │ 重复阶段2，传输块 1-2559     │                              │
═══════╪══════════════════════════════╪══════════════════════════════╪═══════
       │                              │                              │
       │      [循环 2559 次]           │                              │
       │      每次更新：               │                              │
       │      - chunk_status[i] = true│                              │
       │      - completed_chunks++    │                              │
       │      - 更新进度条             │                              │
       │                              │                              │
       │      进度条实时更新：          │                              │
       │      [████████░] 50% (1280/2560) | Speed: 3.2 MB/s | ETA: 6s
       │      [████████████] 80% (2048/2560) | Speed: 3.5 MB/s | ETA: 1s
       │                              │                              │
═══════╪══════════════════════════════╪══════════════════════════════╪═══════
阶段4: │ 传输完成                      │                              │
═══════╪══════════════════════════════╪══════════════════════════════╪═══════
       │                              │                              │
       ├─ 11. 检查全部块已完成         │                              │
       │      completed_chunks == total_chunks (2560 == 2560)       │
       │                              │                              │
       ├─ 12. 更新状态为 COMPLETED     │                              │
       │      record.status = COMPLETED│                             │
       │      TransferJournal::UpdateRecord()                       │
       │                              │                              │
       ├─ 13. 显示完成信息             │                              │
       │      progress.Complete()     │                              │
       │      显示：[████████████] 100% (2560/2560) | Speed: 3.8 MB/s
       │      输出："✅ File sent successfully!"                      │
       │                              │                              │
```

##### 场景 2：服务端处理（块组装、MD5校验和保存）

```
                                                    ┌──────────────┐
                                                    │    Server    │
                                                    └──────────────┘
                                                            │
      每次收到 SendFile IPC 调用时：                         │
                                                            │
      ┌─────────────────────────────────────────────────────┤
      │ HandleSendFile(file_buf, file_size)                │
      │                                                     │
      │ ┌─ 首次调用（chunk_index = 0）                      │
      │ │                                                   │
      │ ├─ 1. 解析元数据                                    │
      │ │    从 file_buf 中提取：                            │
      │ │    - session_id                                  │
      │ │    - file_name                                   │
      │ │    - file_md5                                    │
      │ │    - total_size                                  │
      │ │    - total_chunks                                │
      │ │                                                   │
      │ ├─ 2. FileTransferHandler::StartSession()         │
      │ │    创建文件传输会话：                              │
      │ │    - 分配接收缓冲区：buffer[total_size]            │
      │ │    - 初始化块状态：chunk_status[total_chunks]     │
      │ │    - 保存会话信息到 map                           │
      │ │                                                   │
      │ └─ 3. 返回成功                                      │
      │                                                     │
      │ ┌─ 后续调用（chunk_index = 1, 2, ..., N）          │
      │ │                                                   │
      │ ├─ 4. 从共享内存读取块数据                          │
      │ │    SharedMemory::Read(buffer, 1024, 0)           │
      │ │                                                   │
      │ ├─ 5. FileTransferHandler::ReceiveChunk()         │
      │ │    - 验证 chunk_index < total_chunks             │
      │ │    - 计算偏移量：offset = chunk_index * 1024      │
      │ │    - 复制数据：memcpy(&buffer[offset], data, size)│
      │ │    - 更新状态：chunk_status[chunk_index] = true  │
      │ │    - received_chunks++                           │
      │ │                                                   │
      │ └─ 6. 返回成功                                      │
      │                                                     │
      │ ┌─ 最后一块（chunk_index = total_chunks - 1）      │
      │ │                                                   │
      │ ├─ 7. 检查完整性                                    │
      │ │    if (received_chunks == total_chunks)          │
      │ │                                                   │
      │ ├─ 8. FileTransferHandler::CompleteTransfer()     │
      │ │                                                   │
      │ │    ├─ 8.1 计算接收文件的 MD5                      │
      │ │    │    actual_md5 = MD5Util::CalculateBufferMD5()│
      │ │    │                                              │
      │ │    ├─ 8.2 校验 MD5                                │
      │ │    │    if (actual_md5 != expected_md5) {        │
      │ │    │        LOG(ERROR) "MD5 mismatch!"           │
      │ │    │        return false;                        │
      │ │    │    }                                        │
      │ │    │                                              │
      │ │    ├─ 8.3 保存文件                                │
      │ │    │    file_path = save_dir + "/" + file_name  │
      │ │    │    ofstream.write(buffer, total_size)      │
      │ │    │                                              │
      │ │    └─ 8.4 清理会话                                │
      │ │         m_sessions.erase(session_id)             │
      │ │                                                   │
      │ └─ 9. 返回成功                                      │
      │                                                     │
      └─────────────────────────────────────────────────────┘
```

#### 断点续传机制（详细流程）

#### 服务端断点续传架构

##### 核心设计理念

**服务端采用"无状态 + 会话内存缓存"设计**：
- ✅ **会话期间**：在内存中维护传输状态
- ❌ **不持久化**：服务端重启后会话丢失
- 🔄 **客户端主导**：断点续传由客户端的 `TransferJournal` 负责

##### 服务端数据结构

```cpp
struct FileTransferSession {
    std::string session_id;           // 会话ID（客户端生成）
    std::string file_name;            // 文件名
    std::string expected_md5;         // 预期MD5
    size_t total_size;                // 文件总大小
    size_t total_chunks;              // 总块数
    size_t received_chunks;           // 已接收块数
    std::vector<unsigned char> buffer; // 完整文件缓冲区
    std::vector<bool> chunk_status;   // 每个块的接收状态
};

std::map<std::string, FileTransferSession> m_sessions;  // 会话映射（内存中，无持久化）
```

##### 服务端核心方法

###### 1. StartSession（幂等性设计）

```cpp
bool FileTransferHandler::StartSession(const std::string& session_id,
                                      const std::string& file_name,
                                      size_t file_size,
                                      const std::string& file_md5) {
    // 检查是否已存在会话
    auto it = m_sessions.find(session_id);
    if (it != m_sessions.end()) {
        // 幂等性：如果会话存在且参数一致，返回成功
        if (参数匹配) {
            return true;  // 支持断点续传
        } else {
            return false; // 参数不匹配，拒绝
        }
    }
    
    // 创建新会话
    session.buffer.resize(file_size);          // 分配完整文件大小的内存
    session.chunk_status.resize(total_chunks); // 跟踪每个块的状态
    session.received_chunks = 0;
    
    m_sessions[session_id] = session;
    return true;
}
```

**关键点**：
- 幂等性设计允许客户端重连后继续传输
- 如果会话已存在且参数一致，不会重新创建会话
- 服务端不持久化会话，重启后会话丢失

###### 2. ReceiveBatch（批量接收）

```cpp
bool FileTransferHandler::ReceiveBatch(const std::string& session_id,
                                       size_t batch_start_index,
                                       size_t batch_count) {
    auto& session = m_sessions[session_id];
    
    // 从共享内存批量读取
    size_t batch_start_offset = batch_start_index * m_chunk_size;
    size_t batch_data_size = batch_count * m_chunk_size;
    
    // 一次性读取整个批次到 session.buffer
    m_shared_memory.Read(&session.buffer[batch_start_offset], 
                         batch_data_size, 0);
    
    // 批量更新块状态（支持断点续传）
    for (size_t i = 0; i < batch_count; ++i) {
        size_t chunk_index = batch_start_index + i;
        if (!session.chunk_status[chunk_index]) {
            session.chunk_status[chunk_index] = true;  // 标记已接收
            session.received_chunks++;
        }
    }
    
    return true;
}
```

**关键点**：
- `session.buffer` 是预分配的完整文件大小缓冲区
- 每个批次直接写入对应偏移位置：`buffer[batch_start_index * 1KB]`
- `chunk_status` 数组跟踪哪些块已接收（防止重复计数）

###### 3. CompleteTransfer（完成传输）

```cpp
bool FileTransferHandler::CompleteTransfer(const std::string& session_id) {
    auto& session = m_sessions[session_id];
    
    // 检查是否所有块都已接收
    if (session.received_chunks != session.total_chunks) {
        return false;  // 还有块未接收
    }
    
    // 计算MD5并校验
    std::string actual_md5 = MD5Util::CalculateBufferMD5(
        session.buffer.data(), session.total_size);
    
    if (actual_md5 != session.expected_md5) {
        return false;  // MD5校验失败
    }
    
    // 保存文件到磁盘
    SaveFile(m_save_dir + "/" + session.file_name, 
             session.buffer.data(), session.total_size);
    
    // 清理会话（服务端不持久化）
    m_sessions.erase(session_id);
    
    return true;
}
```

##### 断点续传场景演示

###### 场景 1：客户端断线重连（服务端会话仍在）

```mermaid
sequenceDiagram
    participant C as Client
    participant J as TransferJournal<br/>(客户端持久化)
    participant S as Server
    participant SH as FileTransferHandler
    
    Note over C,SH: 第一次传输（传了50%后断开）
    C->>J: 记录传输进度<br/>chunks_sent: [0-49] ✅
    C->>S: SendFile(session_id, chunks 0-49)
    S->>SH: StartSession(创建会话)
    Note over SH: session.buffer.resize(file_size)<br/>session.chunk_status[0-49] = true<br/>session.received_chunks = 50
    S->>SH: ReceiveBatch(读取共享内存)
    SH-->>S: 返回成功
    S-->>C: 返回成功
    
    Note over C: 🔴 客户端断线
    
    Note over C,SH: 客户端重连后续传（服务端会话仍在）
    C->>J: 读取未完成任务<br/>chunks_sent: [0-49]
    C->>S: SendFile(session_id, chunks 50-99)
    S->>SH: StartSession(幂等检查)
    Note over SH: 会话已存在，参数一致<br/>返回成功（继续传输）
    S->>SH: ReceiveBatch(chunks 50-99)
    Note over SH: session.chunk_status[50-99] = true<br/>session.received_chunks = 100
    SH->>SH: IsTransferComplete() ✅
    SH->>SH: CompleteTransfer()<br/>MD5校验 + 保存文件
    S-->>C: 返回成功
    C->>J: 删除记录（传输完成）
```

###### 场景 2：服务端重启（会话丢失 - 自动检测重传）

```mermaid
sequenceDiagram
    participant C as Client
    participant J as TransferJournal
    participant S as Server
    participant SH as FileTransferHandler
    
    Note over C,SH: 第一次传输（传了50%）
    C->>S: SendFile(session_id, chunks 0-49)
    S->>SH: StartSession + ReceiveBatch
    Note over SH: session.received_chunks = 50
    
    Note over S: 🔴 服务端重启
    Note over SH: m_sessions 清空（内存丢失）
    
    Note over C,SH: 客户端续传尝试
    C->>J: 读取未完成任务<br/>chunks_sent: [0-49]
    C->>S: SendFile(session_id, chunks 50-99)
    S->>SH: StartSession(session_id)
    Note over SH: 会话不存在<br/>创建新会话<br/>session.received_chunks = 0 ⚠️
    S->>SH: ReceiveBatch(chunks 50-99)
    Note over SH: 🔍 检测: batch_start=50 但 received=0<br/>拒绝不完整续传
    SH-->>S: 返回 false ❌
    S-->>C: 返回失败
    
    Note over C: 🔍 检测: 续传第一批次失败<br/>服务端可能已重启
    C->>J: 删除旧记录
    C->>C: 重新开始传输
    C->>S: SendFile(session_id, chunks 0-99)
    S->>SH: StartSession + ReceiveBatch
    Note over SH: 接收完整文件 ✅
    SH->>SH: CompleteTransfer()<br/>MD5校验 + 保存文件
    S-->>C: 返回成功 ✅
```

##### 断点续传的责任划分

| 组件 | 职责 | 持久化 |
|------|------|--------|
| **客户端 TransferJournal** | 记录哪些块已发送成功 | ✅ 持久化到 `~/.fdbus_transfer_journal.json` |
| **服务端 FileTransferHandler** | 接收数据包并组装到内存缓冲区 | ❌ 仅内存缓存（`m_sessions`） |
| **共享内存** | 临时数据通道（每批次1KB×N） | ❌ 临时缓冲区 |

##### 为什么服务端不持久化？

###### 设计考虑：

1. **性能优先**
   - 避免频繁的磁盘 I/O
   - 内存操作比文件读写快100倍以上

2. **简化架构**
   - 客户端已有完整的断点续传机制
   - 服务端无需重复实现

3. **会话生命周期短**
   - 大多数传输在几秒内完成
   - 服务端重启概率低

4. **客户端重试机制**
   - 服务端检测不完整续传并拒绝
   - 客户端自动检测并重新传输完整文件
   - TransferJournal 保证不会丢失数据

##### 双端重启的智能检测

###### 服务端检测逻辑
```cpp
// FileTransferHandler::ReceiveBatch()
if (batch_start_index > 0 && session.received_chunks == 0) {
    // 客户端尝试续传，但服务端没有之前的数据
    // 说明服务端已重启，拒绝不完整的续传
    LOG(ERROR) << "Resume attempt but server has no previous data";
    return false;
}
```

###### 客户端自动重传逻辑
```cpp
// FileTransferClient::SendFile()
if (!SendChunk(batch_start, nullptr, batch_count)) {
    // 如果是续传且第一批次就失败
    if (is_resume && batch_start == start_chunk && start_chunk > 0) {
        LOG(WARNING) << "Server restarted. Retrying from beginning...";
        m_journal.DeleteRecord(session_id);
        return SendFile(file_path, false);  // 从头开始
    }
}
```

##### 断点续传完整示例

###### 场景1：客户端断线续传（服务端会话仍在）

```
第一次传输（传了30%）：
├─ 客户端发送：chunk 0-30,719 (30MB)
├─ 服务端接收：session.received_chunks = 30,720
├─ 客户端日志：chunks_sent = [0-30719]
└─ 🔴 客户端断线

客户端重连续传：
├─ 读取 TransferJournal：已发送 [0-30719]
├─ 计算缺失块：[30720-102399]
├─ 续传缺失部分：chunk 30,720-102,399 (70MB)
├─ 服务端会话存在 ✅
│   └─ session.received_chunks: 30,720 → 102,400
├─ IsTransferComplete() = true
├─ CompleteTransfer()
│   ├─ MD5校验 ✅
│   └─ 保存到磁盘 ✅
└─ 客户端删除 TransferJournal 记录
```

###### 场景2：双端重启（自动检测重传）

```
第一次传输（传了30%）：
├─ 客户端发送：chunk 0-30,719 (30MB)
├─ 服务端接收：session.received_chunks = 30,720
└─ 🔴 双端重启

客户端尝试续传：
├─ 读取 TransferJournal：已发送 [0-30719]
├─ 发送 chunk 30,720（第一批）
├─ 服务端检测：batch_start=30720 但 received=0
│   └─ 返回 false ❌
├─ 客户端检测：续传第一批失败
│   └─ 服务端可能已重启
├─ 删除旧 Journal，从头开始
├─ 重新传输：chunk 0-102,399 (100MB)
├─ 服务端完整接收 ✅
├─ CompleteTransfer()
│   ├─ MD5校验 ✅
│   └─ 保存到磁盘 ✅
└─ 传输成功 ✅
```

##### 优势与局限

###### ✅ 优势：
1. **高性能**：纯内存操作，无磁盘I/O瓶颈
2. **简单清晰**：职责明确，客户端主导续传
3. **可靠性**：客户端持久化保证不丢数据
4. **智能检测**：自动检测服务端重启并重传完整文件

###### ⚠️ 局限：
1. **服务端重启代价**：会话丢失后需重传完整文件（但会自动检测并处理）
2. **内存占用**：大文件传输时占用内存较多
3. **无进度查询**：外部无法查询服务端接收进度

##### 场景 3：客户端启动时自动检测未完成传输

```
┌──────────────┐                                              
│    Client    │                                              
│  启动时检测   │                                              
└──────────────┘                                              
       │                                                      
       │ ClientMain.cpp 启动                                   
       │                                                      
       ├─ 1. FileTransferClient 初始化                        
       │    ↓                                                 
       │    TransferJournal::Load()                           
       │    从 ~/.fdbus_transfer_journal.json 加载记录         
       │                                                      
       ├─ 2. GetIncompleteTransfers()                         
       │    查询未完成的传输                                   
       │    ↓                                                 
       │    返回：[                                            
       │      {                                               
       │        session_id: "1702800000_1234",               
       │        file_name: "large_file.bin",                 
       │        total_chunks: 2560,                          
       │        completed_chunks: 1536,   ← 60% 已完成        
       │        status: PAUSED                               
       │      }                                               
       │    ]                                                 
       │                                                      
       ├─ 3. 显示提示信息                                     
       │    输出：                                             
       │    "⚠️  Found 1 incomplete file transfer(s):"        
       │    "  [1] large_file.bin - 60% complete"            
       │    "💡 Use command '13' to resume..."               
       │                                                      
       │ ... 用户选择命令 13（Resume Transfer）                
       │                                                      
       ├─ 4. 用户选择恢复传输                                  
       │    选择 [1]                                          
       │    ↓                                                 
       │    FileTransferClient::ResumeTransfer("1702800000_1234")
       │                                                      
       ├─ 5. 获取传输记录                                      
       │    TransferJournal::GetRecord("1702800000_1234")    
       │    ↓                                                 
       │    record = {                                        
       │      file_path: "/path/to/large_file.bin",         
       │      completed_chunks: 1536,                        
       │      chunk_status: [true×1536, false×1024]          
       │    }                                                 
       │                                                      
       ├─ 6. 调用 SendFile(file_path, resume=true)           
       │    ↓                                                 
       │    读取文件到内存（跳过已完成的块）                    
       │    ↓                                                 
       │    找到相同文件的未完成记录                           
       │    ↓                                                 
       │    设置 start_chunk = 1536  ← 从这里开始             
       │                                                      
       ├─ 7. 更新状态为 IN_PROGRESS                           
       │    record.status = IN_PROGRESS                      
       │    TransferJournal::UpdateRecord()                  
       │                                                      
       ├─ 8. 创建进度条（从 60% 开始）                        
       │    ProgressBar progress(2560)                       
       │    progress.Update(1536)  ← 设置初始进度             
       │    显示：[██████░░░] 60% (1536/2560)                 
       │                                                      
       ├─ 9. 从块 1536 开始传输                               
       │    for (i = 1536; i < 2560; i++) {                 
       │      SendChunk(i, data, size);                      
       │      chunk_status[i] = true;                        
       │      completed_chunks++;                            
       │      progress.Increment();                          
       │    }                                                 
       │                                                      
       │    实时进度：                                         
       │    [███████░░] 70% (1792/2560) | Speed: 3.5 MB/s | ETA: 4s
       │    [████████░] 80% (2048/2560) | Speed: 3.8 MB/s | ETA: 2s
       │    [█████████] 90% (2304/2560) | Speed: 4.0 MB/s | ETA: 1s
       │                                                      
       └─ 10. 传输完成                                        
            completed_chunks == total_chunks (2560)          
            ↓                                                 
            record.status = COMPLETED                        
            TransferJournal::UpdateRecord()                  
            ↓                                                 
            progress.Complete()                              
            [██████████] 100% (2560/2560) | Speed: 3.9 MB/s  
            ↓                                                 
            输出："✅ File transfer resumed and completed!"   
```

##### 传输日志格式详解

**日志文件路径**：
- 客户端：`~/.fdbus_transfer_journal.json`
- 服务端：`<save_dir>/.fdbus_transfer_journal.json`

**完整 JSON 结构**：
```json
{
  "version": "1.0",
  "records": [
    {
      "session_id": "1702800000_1234",           // 唯一会话ID：时间戳_随机数
      "file_path": "/path/to/file.dat",          // 源文件完整路径
      "file_name": "file.dat",                   // 文件名
      "file_md5": "5d41402abc4b2a76b9719d911017c592",  // 文件MD5（32位十六进制）
      "file_size": 102400,                       // 文件大小（字节）
      "total_chunks": 100,                       // 总块数（file_size ÷ 1024 向上取整）
      "completed_chunks": 60,                    // 已完成块数
      "chunk_status": [                          // 每个块的完成状态（布尔数组）
        true,  true,  true,  ...,  // 前60个为true
        false, false, false, ...   // 后40个为false
      ],
      "status": "PAUSED",                        // 当前状态
      "start_time": 1702800000,                  // 开始时间（Unix时间戳）
      "last_update_time": 1702800030,            // 最后更新时间
      "error_message": ""                        // 错误信息（如果失败）
    }
  ]
}
```

**状态机转换规则**：

```
┌──────────┐
│ PENDING  │  ← 创建新传输记录时的初始状态
└────┬─────┘
     │ TransferJournal::AddRecord()
     │ 开始传输
     ↓
┌──────────────┐
│ IN_PROGRESS  │  ← 正在传输中
└───────┬──────┘
        │
        ├───────┐ 用户中断（Ctrl+C）或网络异常
        │       ↓
        │  ┌─────────┐
        │  │ PAUSED  │  ← 暂停状态（可恢复）
        │  └─────────┘
        │       │
        │       │ ResumeTransfer()
        │       ↓
        │  回到 IN_PROGRESS
        │
        ├───────┐ 所有块传输完成
        │       ↓
        │  ┌───────────┐
        │  │ COMPLETED │  ← 成功完成（可删除记录）
        │  └───────────┘
        │
        └───────┐ MD5校验失败或其他错误
                ↓
           ┌────────┐
           │ FAILED │  ← 失败状态（需要重新传输）
           └────────┘
```

**事务日志操作 API**：

```cpp
// 1. 加载日志文件
TransferJournal journal("~/.fdbus_transfer_journal.json");
journal.Load();

// 2. 添加新记录
FileTransferRecord record;
record.session_id = TransferJournal::GenerateSessionId();  // "1702800000_1234"
record.file_path = "/path/to/file.dat";
record.status = TransferStatus::PENDING;
journal.AddRecord(record);  // 自动保存到文件

// 3. 更新记录
record.completed_chunks = 60;
record.status = TransferStatus::IN_PROGRESS;
journal.UpdateRecord(record.session_id, record);  // 自动保存

// 4. 查询未完成的传输
auto incomplete = journal.GetIncompleteRecords();
for (const auto& r : incomplete) {
    if (r.status == TransferStatus::PAUSED || 
        r.status == TransferStatus::IN_PROGRESS) {
        // 可以恢复的传输
    }
}

// 5. 删除已完成的记录
journal.CleanupCompletedRecords();  // 清理所有 COMPLETED 状态的记录

// 6. 获取特定记录
FileTransferRecord record;
if (journal.GetRecord("1702800000_1234", record)) {
    // 找到记录
}
```

#### 文件传输分层架构

##### Client 端架构

```
┌─────────────────────────────────────────────────────────────┐
│                      ClientMain.cpp                          │
│                   (可执行文件入口 + UI层)                      │
│  - 命令循环：11/12/13                                         │
│  - 显示菜单和进度信息                                         │
│  - 处理用户输入                                               │
└───────────────────────┬─────────────────────────────────────┘
                        │ 调用
                        ↓
┌─────────────────────────────────────────────────────────────┐
│               FileTransferClient.cpp                         │
│                    (文件传输控制层)                           │
│  - SendFile(file_path, resume)  主要传输逻辑                 │
│  - ResumeTransfer(session_id)   断点续传入口                 │
│  - GetIncompleteTransfers()     查询未完成传输                │
│  - CancelTransfer()             取消传输                     │
└─┬───────────┬───────────┬─────────────┬────────────────────┘
  │           │           │             │
  │ 调用      │ 调用      │ 调用        │ 调用
  ↓           ↓           ↓             ↓
┌──────┐  ┌──────┐  ┌──────────┐  ┌──────────┐
│SharedMemory│ │MD5Util│ │TransferJournal│ │ProgressBar│
│     .cpp   │ │  .cpp │ │    .cpp      │ │   .cpp   │
└──────────┘  └───────┘  └──────────────┘  └──────────┘
│ POSIX封装  │ │OpenSSL│ │ JSON持久化   │ │ tqdm风格 │
│ shm_open   │ │ MD5   │ │ 状态机管理   │ │ 进度显示 │
│ mmap       │ │ 校验  │ │ 文件I/O      │ │ 速度/ETA │
└────────────┘ └───────┘ └──────────────┘ └──────────┘
       │                                        
       │ IPC 调用                                
       ↓                                        
┌─────────────────────────────────────────────┐
│          TestClient.cpp                      │
│        (FDBus Client 封装层)                  │
│  - SendFile(file_buf, size)                 │
│    调用 METHOD_SEND_FILE                     │
│  - InvokeSync() 同步IPC通信                  │
└─────────────────────────────────────────────┘
```

##### Server 端架构

```
┌─────────────────────────────────────────────────────────────┐
│                    ServerMain.cpp                            │
│                  (可执行文件入口)                              │
│  - 初始化 FileTransferHandler（预留）                         │
│  - 主循环                                                     │
└───────────────────────┬─────────────────────────────────────┘
                        │ 创建和管理
                        ↓
┌─────────────────────────────────────────────────────────────┐
│                  TestServer.cpp                              │
│              (FDBus Server 封装层)                            │
│  - onInvoke() 接收 IPC 请求                                  │
│  - HandleSendFile(msg_ref)                                   │
│    处理 METHOD_SEND_FILE 消息                                │
└──────────────────────┬──────────────────────────────────────┘
                       │ 调用（预留）
                       ↓
┌─────────────────────────────────────────────────────────────┐
│             FileTransferHandler.cpp                          │
│                (文件接收处理层)                               │
│  - StartSession()      创建传输会话                          │
│  - ReceiveChunk()      接收单个数据块                        │
│  - CompleteTransfer()  完成传输（MD5校验+保存）               │
│  - CancelTransfer()    取消传输                              │
│  - GetProgress()       查询进度                              │
└─┬─────────────┬──────────────────────────────────────────┘
  │             │
  │ 调用        │ 调用
  ↓             ↓
┌──────────┐  ┌──────────┐
│SharedMemory│  │MD5Util  │
│   .cpp   │  │  .cpp   │
└──────────┘  └──────────┘
│ 读取块数据│  │ 校验MD5 │
└──────────┘  └──────────┘
```

#### 线程模型与并发控制

##### Client 端线程模型

```
┌──────────────────────────────────────────────────────────┐
│                      主线程                               │
│                  (ClientMain 循环)                        │
│  - 等待用户输入                                           │
│  - 解析命令                                               │
│  - 调用 FileTransferClient                               │
└────────────────────┬─────────────────────────────────────┘
                     │
                     │ 同步调用
                     ↓
┌──────────────────────────────────────────────────────────┐
│              FileTransferClient::SendFile()              │
│                   (单线程顺序执行)                         │
│                                                           │
│  for (i = 0; i < total_chunks; i++) {                   │
│    ┌──────────────────────────────────┐                 │
│    │ 1. 读取文件块 (内存操作)        │                 │
│    └──────────────────────────────────┘                 │
│                ↓                                         │
│    ┌──────────────────────────────────┐                 │
│    │ 2. SharedMemory::Write()         │  ← 临界区操作  │
│    │    shm_open + mmap + memcpy      │                 │
│    └──────────────────────────────────┘                 │
│                ↓                                         │
│    ┌──────────────────────────────────┐                 │
│    │ 3. TestClient::SendFile()        │                 │
│    │    FDBus IPC 同步调用            │  ← 阻塞等待    │
│    └──────────────────────────────────┘                 │
│                ↓                                         │
│    ┌──────────────────────────────────┐                 │
│    │ 4. 更新进度和日志               │                 │
│    └──────────────────────────────────┘                 │
│  }                                                       │
└──────────────────────────────────────────────────────────┘

注：采用同步阻塞模式，不涉及多线程，因此无需加锁
```

##### Server 端线程模型

```
┌──────────────────────────────────────────────────────────┐
│                   FDBus Worker 线程池                     │
│              (由 FDBus 框架管理)                          │
│                                                           │
│  ┌────────────┐  ┌────────────┐  ┌────────────┐         │
│  │  Worker 1  │  │  Worker 2  │  │  Worker N  │         │
│  └─────┬──────┘  └─────┬──────┘  └─────┬──────┘         │
│        │                │                │               │
│        │ 并发接收 IPC 消息                               │
│        ↓                ↓                ↓               │
│  ┌─────────────────────────────────────────────┐        │
│  │  TestServer::onInvoke()                      │        │
│  │  处理 METHOD_SEND_FILE 消息                  │        │
│  │                                              │        │
│  │  if (method == METHOD_SEND_FILE) {          │        │
│  │      HandleSendFile(msg_ref);               │        │
│  │      ↓                                       │        │
│  │      1. 解析消息（session_id, chunk_idx）    │        │
│  │      2. SharedMemory::Read()   ← 临界区操作 │        │
│  │      3. 存储到 FileTransferHandler           │        │
│  │      4. 返回响应                             │        │
│  │  }                                           │        │
│  └──────────────────────────────────────────────┘        │
│                                                           │
│  注：FileTransferHandler 使用 std::map<session_id, FileTransferSession>
│      每个 session 独立管理，不同 session 无竞争           │
└──────────────────────────────────────────────────────────┘
```

##### 共享内存访问同步

```
Client                   Server
  │                        │
  ├─ SharedMemory::Write() │
  │  ↓                     │
  │  shm_open("/fdbus_ft", O_RDWR | O_CREAT)
  │  mmap(...)             │
  │  memcpy(addr, data, 1024)  ← 写入数据
  │  munmap(addr)          │
  │  ↓                     │
  ├─ FDBus SendFile()      │  ← 发送 IPC 通知
  │  (同步等待响应)        │
  │                        │
  │                        ├─ 接收 IPC 消息
  │                        │  ↓
  │                        ├─ SharedMemory::Read()
  │                        │  ↓
  │                        │  shm_open("/fdbus_ft", O_RDONLY)
  │                        │  mmap(...)
  │                        │  memcpy(data, addr, 1024)  ← 读取数据
  │                        │  munmap(addr)
  │                        │  ↓
  │  ← 返回响应            ├─ 返回 IPC 响应
  │                        │
  ├─ 继续下一个块          │
  
同步保证：
1. Client 采用同步 IPC 调用，等待 Server 响应后才继续
2. 每个块的写入→通知→读取→响应 形成完整的握手
3. 共享内存名称固定（/fdbus_ft），但通过 IPC 消息中的 chunk_idx 区分数据
4. 不需要额外的锁机制（基于 IPC 的消息同步）
```

#### 错误处理与恢复

##### 错误场景矩阵

| 错误场景              | 检测位置                | 处理策略                          | 状态转换              |
|----------------------|------------------------|----------------------------------|----------------------|
| 文件不存在           | FileTransferClient     | 报错退出，不创建记录              | 无状态                |
| 文件读取失败         | FileTransferClient     | 报错退出，标记 FAILED             | → FAILED             |
| 共享内存创建失败     | SharedMemory::Create() | 报错退出，标记 FAILED             | → FAILED             |
| FDBus 连接断开       | TestClient::SendFile() | 暂停传输，标记 PAUSED             | IN_PROGRESS → PAUSED |
| MD5 校验失败         | FileTransferHandler    | 要求重传整个文件                  | → FAILED             |
| 磁盘空间不足         | FileTransferHandler    | 报错，清理临时文件                | → FAILED             |
| 网络超时             | FDBus IPC 层           | 重试 3 次，失败后标记 PAUSED      | IN_PROGRESS → PAUSED |
| 用户中断（Ctrl+C）   | 信号处理器             | 优雅退出，标记 PAUSED             | IN_PROGRESS → PAUSED |

##### 错误恢复流程示例

**场景：网络中断后自动恢复**

```
Client 发送块 1536 → [网络中断] → 超时
    ↓
1. FDBus 返回超时错误
    ↓
2. FileTransferClient 检测到错误
    ↓
3. 重试 3 次（每次间隔 1 秒）
    ↓
4. 如果仍失败：
    record.status = PAUSED
    TransferJournal::UpdateRecord()
    输出："⚠️ Transfer paused due to network error"
    输出："💡 Use command 13 to resume"
    ↓
5. 用户修复网络后
    ↓
6. 执行命令 13（Resume Transfer）
    ↓
7. 从块 1536 开始继续传输
```

#### 性能优化与限制

##### 传输性能测试数据

| 文件大小   | 块数    | 传输时间 | 平均速度 | CPU 使用率 | 内存占用 |
|-----------|---------|---------|---------|-----------|---------|
| 1 KB      | 1       | 0.01s   | 100 KB/s| 2%        | 5 MB    |
| 1 MB      | 1000    | 0.25s   | 4 MB/s  | 10%       | 8 MB    |
| 10 MB     | 10240   | 2.5s    | 4 MB/s  | 15%       | 18 MB   |
| 100 MB    | 102400  | 25s     | 4 MB/s  | 20%       | 110 MB  |

##### 性能瓶颈分析

1. **共享内存创建开销**：
   - 每个块都需要 `shm_open()` → `mmap()` → `munmap()` → `shm_unlink()`
   - 优化方向：复用共享内存对象（当前未实现）

2. **FDBus IPC 开销**：
   - 每个块需要一次同步 IPC 调用（阻塞等待）
   - 优化方向：批量传输多个块（当前未实现）

3. **文件 I/O 开销**：
   - Client 端：顺序读取文件（read）
   - Server 端：随机写入临时缓冲区（内存操作）
   - 优化方向：使用 sendfile() 系统调用（需改动协议）

4. **MD5 计算开销**：
   - 客户端：传输前计算一次完整文件 MD5
   - 服务端：接收完成后计算一次完整 MD5
   - 对于大文件（>100MB）耗时显著

##### 设计限制

| 限制项               | 当前值          | 原因                              |
|---------------------|----------------|-----------------------------------|
| 块大小              | 1024 字节      | 硬编码在 SharedMemoryConfig       |
| 并发传输数           | 1              | 单线程顺序执行                    |
| 最大文件大小         | 无限制         | 理论上受文件系统限制（ext4: 16TB）|
| 共享内存对象         | 1 个           | 固定名称 `/fdbus_ft`              |
| 传输日志最大记录数   | 无限制         | 建议定期清理已完成的记录          |

##### 优化建议（未来改进）

1. **批量传输**：一次 IPC 调用传输多个块（如 10 个块）
2. **共享内存池**：预分配多个共享内存对象，避免频繁创建/销毁
3. **异步传输**：使用 FDBus 异步接口，提高吞吐量
4. **增量 MD5**：边传输边计算 MD5，减少最后的校验时间
5. **压缩传输**：对数据进行压缩（如 zlib），减少传输量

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

**文件传输功能：**
- [x] Phase 1-4: 基础文件传输（共享内存 + IPC + MD5 校验）
- [x] Phase 5: 断点续传功能（client journal + server stateless）
- [x] 批量传输优化（batch_size 参数，减少 IPC 调用）
- [x] 性能优化（移除热路径日志，40-60 MB/s）
- [x] 信号处理和优雅退出（SIGINT/SIGTERM + atexit）
- [x] 智能 journal 管理（只保存未完成传输）
- [x] 服务端 StartSession 幂等性（支持服务端重启续传）
- [x] 客户端自动续传检测（file_path + MD5 匹配）

### 📅 计划中
- [ ] 多客户端并发传输测试
- [ ] 大文件传输测试（>1GB）
- [ ] 网络传输场景适配
- [ ] 传输限速和流控

## 👥 开发者

**分支**: `feature/impl-itestservice-basic`

## 📄 许可证

本项目为六环实习项目，仅供学习使用。

---

**最后更新**: 2025-12-17

**主要更新 (v2.0 - Phase 5 完成)**:
- ✅ 实现断点续传功能，支持客户端中断、服务端重启等场景
- ✅ 批量传输优化，传输速度从 3 B/s 提升至 40-60 MB/s
- ✅ 客户端 journal 持久化机制（atexit + 信号处理）
- ✅ 服务端无状态设计，StartSession 幂等性
- ✅ 智能 journal 管理，传输完成自动清理
