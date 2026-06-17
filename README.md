# IoT SDK

基于libuv的C++ IoT设备SDK，支持TCP通信和数据上报，内置多级别日志系统。

## 功能特性

- **TCP客户端**: 基于libuv的异步TCP客户端，支持自动重连
- **数据上报**: 定时或手动上报设备数据，支持JSON格式
- **日志系统**: 支持DEBUG/INFO/WARN/ERROR/FATAL五个级别，便于问题排查
- **安全通信**: 支持mbedTLS进行加密通信
- **数据压缩**: 支持zlib进行数据压缩
- **交叉编译**: 支持ARM等平台的交叉编译

## 项目结构

```
iot-sdk/
├── CMakeLists.txt              # CMake构建配置
├── build.sh                    # IoT SDK编译脚本
├── build_third_party.sh        # 第三方库编译脚本
├── cmake/
│   └── toolchain-arm-linux.cmake  # ARM交叉编译工具链
├── include/iot/
│   ├── logger.h                # 日志系统头文件
│   ├── tcp_client.h            # TCP客户端头文件
│   └── data_reporter.h         # 数据上报头文件
├── src/
│   ├── logger.cpp              # 日志系统实现
│   ├── tcp_client.cpp          # TCP客户端实现
│   └── data_reporter.cpp       # 数据上报实现
└── examples/
    ├── main.cpp                # 示例程序
    └── test_server.cpp         # 测试服务器
```

## 依赖库

| 库 | 默认版本 | 说明 |
|---|---|---|
| libuv | v1.48.0 | 跨平台异步I/O库 |
| zlib | 1.3.1 | 压缩库 |
| mbedTLS | v3.6.0 | TLS/SSL加密库 |

## 前置依赖

- Git
- CMake (>= 3.10)
- C/C++ 编译器 (gcc/clang)
- make
- pkg-config

## 快速开始

### 1. 编译第三方库

```bash
# 赋予执行权限
chmod +x build_third_party.sh

# 编译所有第三方库（使用默认版本）
./build_third_party.sh

# 指定版本编译
./build_third_party.sh --libuv-version v1.44.2 --zlib-version 1.2.13 --mbedtls-version v2.28.5

# 只编译libuv
./build_third_party.sh libuv

# 清理后重新编译
./build_third_party.sh -c libuv
```

### 2. 编译IoT SDK

```bash
# 赋予执行权限
chmod +x build.sh

# 编译IoT SDK
./build.sh

# 指定第三方库目录
./build.sh --thirdparty-dir /path/to/third_party/install

# 不编译示例程序
./build.sh --no-examples

# 不使用mbedtls和zlib
./build.sh --no-mbedtls --no-zlib

# 清理后重新编译
./build.sh -c
```

## 交叉编译

### ARM Linux交叉编译

```bash
# 1. 编译第三方库（使用ARM工具链）
./build_third_party.sh -t cmake/toolchain-arm-linux.cmake

# 2. 编译IoT SDK（使用ARM工具链）
./build.sh -t cmake/toolchain-arm-linux.cmake
```

### 自定义工具链

创建自定义工具链文件 `cmake/toolchain-custom.cmake`:

```cmake
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)

set(CMAKE_FIND_ROOT_PATH /usr/aarch64-linux-gnu)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
```

然后使用:

```bash
./build_third_party.sh -t cmake/toolchain-custom.cmake
./build.sh -t cmake/toolchain-custom.cmake
```

## 第三方库版本管理

### 指定版本方式

1. **命令行参数**（优先级最高）:
```bash
./build_third_party.sh --libuv-version v1.44.2 --zlib-version 1.2.13
```

2. **环境变量**:
```bash
export LIBUV_VERSION=v1.44.2
export ZLIB_VERSION=1.2.13
export MBEDTLS_VERSION=v2.28.5
./build_third_party.sh
```

3. **默认版本**（在脚本中定义）:
- libuv: v1.48.0
- zlib: 1.3.1
- mbedTLS: v3.6.0

### 版本变更检测

脚本会自动检测版本变化：
- 当指定的版本与已下载的版本不同时，自动删除旧源码并重新下载
- 使用 `-c` 参数可强制清理所有构建产物后重新构建

## 使用示例

### 日志系统

```cpp
#include "iot/logger.h"

// 设置日志级别
iot::Logger::instance().set_level(iot::LogLevel::DEBUG);

// 设置日志输出文件
iot::Logger::instance().set_output_file("app.log");

// 使用日志宏
LOG_DEBUG("Debug message");
LOG_INFO("Info message");
LOG_WARN("Warning message");
LOG_ERROR("Error message");
LOG_FATAL("Fatal message");

// 使用带标签的日志
LOG_TAG_INFO("SENSOR", "Temperature reading: 25.5");
LOG_TAG_ERROR("NETWORK", "Connection failed");
```

### TCP客户端

```cpp
#include "iot/tcp_client.h"

uv_loop_t* loop = uv_default_loop();
iot::TcpClient client(loop);

// 设置回调
client.set_connect_callback([](bool success) {
    if (success) {
        std::cout << "Connected!" << std::endl;
    }
});

client.set_data_callback([](const char* data, ssize_t length) {
    std::string received(data, length);
    std::cout << "Received: " << received << std::endl;
});

// 启用自动重连
client.set_auto_reconnect(true, 5000);

// 连接服务器
client.connect("127.0.0.1", 8080);

// 发送数据
client.send("Hello Server");

// 运行事件循环
uv_run(loop, UV_RUN_DEFAULT);
```

### 数据上报

```cpp
#include "iot/data_reporter.h"

uv_loop_t* loop = uv_default_loop();
iot::DataReporter reporter(loop);

// 设置设备ID
reporter.set_device_id("device_001");

// 设置发送回调
reporter.set_send_callback([&](const std::string& data) -> bool {
    return client.send(data);
});

// 添加数据源
reporter.add_data_source("temperature", []() -> std::string {
    return "25.5";
});

reporter.add_data_source("humidity", []() -> std::string {
    return "60.2";
});

// 启动定时上报（每5秒）
reporter.start_report(5000);

// 或手动触发上报
reporter.report_now();
```

## 日志关键词查询

日志格式便于使用grep等工具进行关键词搜索：

```bash
# 查找所有错误日志
grep "ERROR" iot_device.log

# 查找特定模块的日志
grep "SENSOR" iot_device.log

# 查找特定设备的日志
grep "device_001" iot_device.log

# 查找连接相关的日志
grep -i "connect" iot_device.log

# 查找特定时间范围的日志
grep "2024-01-01 10:" iot_device.log

# 查找多个关键词
grep -E "ERROR|WARN" iot_device.log

# 查找特定文件的日志
grep "tcp_client.cpp" iot_device.log

# 查找特定函数的日志
grep "on_connect" iot_device.log
```

## 日志格式

```
[2024-01-01 10:30:45.123][INFO ][SENSOR] Temperature reading: 25.5 (src/sensor.cpp:42 in read_temperature)
│                    │      │      │      │                           │                    │
│                    │      │      │      │                           │                    └── 函数名
│                    │      │      │      │                           └── 文件:行号
│                    │      │      │      └── 日志消息
│                    │      │      └── 标签（可选）
│                    │      └── 日志级别
│                    └── 时间戳（毫秒精度）
└── 日志开始标记
```

## CMake配置选项

| 选项 | 默认值 | 说明 |
|---|---|---|
| `BUILD_EXAMPLES` | ON | 是否编译示例程序 |
| `USE_MBEDTLS` | ON | 是否启用mbedTLS支持 |
| `USE_ZLIB` | ON | 是否启用zlib支持 |
| `THIRDPARTY_DIR` | "" | 第三方库安装目录 |

## 目录结构说明

编译完成后，目录结构如下：

```
iot-sdk/
├── third_party/
│   ├── build/          # 第三方库构建目录
│   └── install/        # 第三方库安装目录
│       ├── include/
│       └── lib/
├── build/              # IoT SDK构建目录
├── install/            # IoT SDK安装目录
│   ├── include/
│   ├── lib/
│   └── bin/
└── ...
```

## 测试

1. 启动测试服务器：
```bash
./install/bin/test-server
```

2. 运行示例程序：
```bash
./install/bin/iot-example
```

3. 查看日志：
```bash
tail -f iot_device.log
```

## 常见问题

### Q: 如何只编译libuv，不编译mbedtls和zlib？

A: 
```bash
# 只编译libuv
./build_third_party.sh libuv

# 编译IoT SDK时不使用mbedtls和zlib
./build.sh --no-mbedtls --no-zlib
```

### Q: 如何指定特定版本的库？

A:
```bash
# 使用命令行参数
./build_third_party.sh --libuv-version v1.44.2 --zlib-version 1.2.13

# 或使用环境变量
export LIBUV_VERSION=v1.44.2
export ZLIB_VERSION=1.2.13
./build_third_party.sh
```

### Q: 交叉编译时找不到库怎么办？

A: 确保：
1. 使用正确的工具链文件
2. 第三方库已使用相同工具链编译
3. 指定正确的第三方库目录：`./build.sh --thirdparty-dir /path/to/libs`

### Q: 如何清理所有编译产物？

A:
```bash
# 清理第三方库
./build_third_party.sh -c

# 清理IoT SDK
./build.sh -c

# 或手动删除
rm -rf third_party/build third_party/install build install
```

## 许可证

MIT License