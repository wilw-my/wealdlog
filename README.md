# wealdLog

一个单头文件、C++11、可裸机运行的轻量日志库。

## 特性

- **单头文件**：只有 `wealdlog.h`，所有定义都在头文件里，拷贝即用。
- **零依赖**：不使用 STL 容器、`std::string`、iostream、异常、RTTI；裸机可编译。
- **输出可插拔**：通过 sink 回调写出，串口、文件、内存、网络由你决定。
- **双重日志级别**：编译期 `LOGLEVEL` 裁剪不需要的级别（省代码体积），运行期 `setLevel()` 动态调整。
- **`{}` 占位符格式化**：支持字符串、字符、布尔、所有标准整型、`float`/`double`、指针，手写转换，不依赖 `printf`。
- **颜色日志**：ANSI 转义码，仅对级别标签上色；经典 Windows 控制台自动开启 VT 模式。
- **按日文件日志**：可选 `LOGTOFILE`，自动生成 `年-月-日.log`，跨天自动换文件，文件内不含颜色码。
- **遵循 `wilw_` 代码规范**：变量小蛇形、函数小驼峰、类大驼峰、常量大蛇形、命名空间小写、宏全大写无下划线。

## 快速开始

### 桌面 / 主机（输出到 stdout）

```cpp
#include "wealdlog.h"

int main() {
    wealdlog::getLogger().setLevel(wealdlog::LogLevel::Debug);

    int max_count = 12;
    LOGINFO("device={} count={}", "thermometer", max_count);
    LOGWARN("threshold overflow value={}", -42);
    return 0;
}
```

```bash
clang++ -std=c++11 -DLOGHOSTED -DLOGLEVEL=0 example.cpp -o a.exe
```

### 裸机 / 无标准库（自己接 sink）

```cpp
#include "wealdlog.h"

void uartSink(const char* data, int length, void* context)
{
    (void)context;
    // UART_Write(data, length);
}

int main() {
    wealdlog::getLogger().setSink(uartSink, nullptr);
    wealdlog::getLogger().setLevel(wealdlog::LogLevel::Trace);
    LOGINFO("sensor ready");
    return 0;
}
```

```bash
clang++ -std=c++11 -DLOGLEVEL=0 example.cpp -o a.elf
```

裸机路径不引入任何标准库头，也不链接任何运行库。

### 输出 `.log` 文件（按当天日期命名）

```bash
clang++ -std=c++11 -DLOGHOSTED -DLOGTOFILE=1 -DLOGLEVEL=0 example.cpp -o a.exe
```

启用后自动在当前目录创建 `2026-12-27.log`（形如 `年-月-日.log`）并以追加方式写入，同时照常输出到控制台；跨过午夜自动切换到新日期文件。文件里会剥离 ANSI 颜色码，控制台仍保留颜色。

需要自定义目录或关闭控制台回显：

```cpp
wealdlog::getLogger().setLogFile("logs", false);  // 写到 logs\年-月-日.log，不回显到控制台
wealdlog::getLogger().closeLogFile();             // 停止写文件
```

`setLogFile()` 返回 `bool`，打开失败（例如目录不存在）时返回 `false`。也可以只定义 `-DLOGTOFILE=1` 而不定义 `LOGHOSTED`，此时仅写文件、不输出到控制台。

## 编译选项

所有宏均为全大写、无下划线。用 `-D` 传入即可覆盖默认值。

| 宏 | 默认值 | 说明 |
|---|---|---|
| `LOGHOSTED` | 未定义 | 定义后引入 `<cstdio>`，默认 sink 输出到 stdout；未定义时默认 sink 为空 |
| `LOGLEVEL` | `2` | 编译期裁剪：`0`=全开(Trace)，`1`=Debug起，`2`=Info起，`3`=Warn起，`4`=Error起，`5`=仅Fatal，`6`=全关 |
| `LOGBUFSIZE` | `256` | 内部格式化缓冲区字节数，超出自动截断 |
| `LOGCOLOR` | `LOGHOSTED` 下为 `1`，否则 `0` | `1` 开启 ANSI 颜色，`0` 纯文本 |
| `LOGWINVT` | Windows + `LOGHOSTED` + 颜色开启时为 `1`，否则 `0` | `1` 时首次写日志自动开启控制台 VT 模式，让经典 conhost 支持 ANSI |
| `LOGTOFILE` | `0` | `1` 时启用按日文件日志，自动创建 `年-月-日.log`（引入 `<cstdio>` 与 `<ctime>`） |
| `LOGFILEPATHSIZE` | `260` | 日志文件路径缓冲区字节数（含目录与文件名） |

## API

全部位于命名空间 `wealdlog`：

```cpp
enum class LogLevel { Trace, Debug, Info, Warn, Error, Fatal, Off };
using WriteFunc = void (*)(const char* data, int length, void* context);

class Logger {
public:
    void setSink(WriteFunc func, void* ctx);   // 设置输出回调
    void setLevel(LogLevel level);             // 设置运行期级别阈值
    LogLevel getLevel() const;                 // 读取当前阈值
    void setColor(bool enabled);               // 开关颜色
#if LOGTOFILE
    bool setLogFile(const char* directory = nullptr, bool echo = true);
    void closeLogFile();                       // 关闭文件日志
#endif
};

Logger& getLogger();                           // 全局 logger（函数内静态，单实例）
```

日志宏：`LOGTRACE` / `LOGDEBUG` / `LOGINFO` / `LOGWARN` / `LOGERROR` / `LOGFATAL`，用法为 `LOGINFO("x={}", x)`。

输出格式：

```text
[INFO] source.cpp:42 message here
```

级别标签共 4 字符宽（`TRAC`/`DEBU`/`INFO`/`WARN`/`ERRO`/`FATA`）。颜色映射：`TRAC` 灰、`DEBU` 青、`INFO` 绿、`WARN` 黄、`ERRO` 红、`FATA` 亮红。

## 代码风格

| 元素 | 规则 | 示例 |
|---|---|---|
| 变量、成员 | 小蛇形 | `int max_count` |
| 函数、方法 | 小驼峰 | `void calculateSize()` |
| 类、枚举、类型别名 | 大驼峰 | `class Logger` |
| 常量 | 大蛇形 | `const int MAX_SIZE` |
| 命名空间 | 全小写 | `namespace wealdlog` |
| 宏 | 全大写，无下划线 | `#define LOGBUFSIZE 256` |

其它约定：不用 `goto`；4 空格缩进；`main` 的左大括号同行，其余函数左大括号换行；命名空间只用于库代码。

## 目录结构

```text
wealdlog.h              库本体（唯一需要的文件）
example.cpp             使用示例
LICENSE                 MIT 开源协议
README.md               本文档
.gitignore              忽略编译产物
.github/workflows/      CI：hosted 编译运行 + 文件日志 + 裸机语法检查
```

## 许可

MIT，详见 [LICENSE](LICENSE)。
