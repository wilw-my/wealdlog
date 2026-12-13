#pragma once

/*
Hello everone who can look there
*There is the log lib of weald
*You can download it free
                                        */

#if defined(LOGHOSTED)
#include <cstdio>
#endif

namespace wealdlog {

enum class LogLevel {
    Trace,
    Debug,
    Info,
    Warn,
    Error,
    Fatal,
    Off
};

using WriteFunc = void (*)(const char* data, int length, void* context);

#if defined(LOGHOSTED)
inline void defaultSink(const char* data, int length, void* context)
{
    (void)context;
    std::fwrite(data, 1, static_cast<unsigned int>(length), stdout);
}
#else
inline void defaultSink(const char* data, int length, void* context)
{
    (void)data;
    (void)length;
    (void)context;
}
#endif

#if !defined(LOGBUFSIZE)
#define LOGBUFSIZE 256
#endif

#if !defined(LOGCOLOR)
#if defined(LOGHOSTED)
#define LOGCOLOR 1
#else
#define LOGCOLOR 0
#endif
#endif

#if !defined(LOGWINVT)
#if defined(LOGHOSTED) && defined(_WIN32) && LOGCOLOR != 0
#define LOGWINVT 1
#else
#define LOGWINVT 0
#endif
#endif

inline void appendText(char* buffer, int& pos, int capacity, const char* text)
{
    while (*text != '\0' && pos < capacity - 1) {
        buffer[pos] = *text;
        pos++;
        text++;
    }
}

inline void appendChar(char* buffer, int& pos, int capacity, char value)
{
    if (pos < capacity - 1) {
        buffer[pos] = value;
        pos++;
    }
}

inline void appendUnsigned(char* buffer, int& pos, int capacity, unsigned long long value, int base)
{
    char digits[32];
    int length = 0;
    const char* alphabet = "0123456789abcdef";

    if (value == 0) {
        digits[length] = '0';
        length++;
    }
    while (value > 0 && length < 32) {
        digits[length] = alphabet[value % static_cast<unsigned long long>(base)];
        length++;
        value /= static_cast<unsigned long long>(base);
    }
    while (length > 0 && pos < capacity - 1) {
        length--;
        buffer[pos] = digits[length];
        pos++;
    }
}

inline void appendSigned(char* buffer, int& pos, int capacity, long long value)
{
    if (value < 0) {
        appendChar(buffer, pos, capacity, '-');
        appendUnsigned(buffer, pos, capacity, static_cast<unsigned long long>(-value), 10);
    } else {
        appendUnsigned(buffer, pos, capacity, static_cast<unsigned long long>(value), 10);
    }
}

inline void appendFloat(char* buffer, int& pos, int capacity, double value)
{
    if (value < 0) {
        appendChar(buffer, pos, capacity, '-');
        value = -value;
    }

    unsigned long long whole = static_cast<unsigned long long>(value);
    appendUnsigned(buffer, pos, capacity, whole, 10);
    appendChar(buffer, pos, capacity, '.');

    double fraction = value - static_cast<double>(whole);
    for (int index = 0; index < 6; index++) {
        fraction *= 10.0;
        int digit = static_cast<int>(fraction);
        appendChar(buffer, pos, capacity, static_cast<char>('0' + digit));
        fraction -= static_cast<double>(digit);
    }
}

inline void appendValue(char* buffer, int& pos, int capacity, const char* value)
{
    if (value == nullptr) {
        appendText(buffer, pos, capacity, "(null)");
    } else {
        appendText(buffer, pos, capacity, value);
    }
}

inline void appendValue(char* buffer, int& pos, int capacity, char value)
{
    appendChar(buffer, pos, capacity, value);
}

inline void appendValue(char* buffer, int& pos, int capacity, bool value)
{
    appendText(buffer, pos, capacity, value ? "true" : "false");
}

inline void appendValue(char* buffer, int& pos, int capacity, int value)
{
    appendSigned(buffer, pos, capacity, value);
}

inline void appendValue(char* buffer, int& pos, int capacity, unsigned int value)
{
    appendUnsigned(buffer, pos, capacity, value, 10);
}

inline void appendValue(char* buffer, int& pos, int capacity, long value)
{
    appendSigned(buffer, pos, capacity, value);
}

inline void appendValue(char* buffer, int& pos, int capacity, unsigned long value)
{
    appendUnsigned(buffer, pos, capacity, value, 10);
}

inline void appendValue(char* buffer, int& pos, int capacity, long long value)
{
    appendSigned(buffer, pos, capacity, value);
}

inline void appendValue(char* buffer, int& pos, int capacity, unsigned long long value)
{
    appendUnsigned(buffer, pos, capacity, value, 10);
}

inline void appendValue(char* buffer, int& pos, int capacity, float value)
{
    appendFloat(buffer, pos, capacity, static_cast<double>(value));
}

inline void appendValue(char* buffer, int& pos, int capacity, double value)
{
    appendFloat(buffer, pos, capacity, value);
}

inline void appendValue(char* buffer, int& pos, int capacity, const void* value)
{
    appendText(buffer, pos, capacity, "0x");
    appendUnsigned(buffer, pos, capacity, reinterpret_cast<unsigned long long>(value), 16);
}

inline void formatImpl(char* buffer, int& pos, int capacity, const char* format)
{
    appendText(buffer, pos, capacity, format);
}

template<typename T, typename... Args>
void formatImpl(char* buffer, int& pos, int capacity, const char* format, T value, Args... args)
{
    while (*format != '\0') {
        if (*format == '{' && *(format + 1) == '}') {
            appendValue(buffer, pos, capacity, value);
            formatImpl(buffer, pos, capacity, format + 2, args...);
            return;
        }
        appendChar(buffer, pos, capacity, *format);
        format++;
    }
}

const char* const COLOR_RESET = "\033[0m";
const char* const COLOR_TRACE = "\033[90m";
const char* const COLOR_DEBUG = "\033[36m";
const char* const COLOR_INFO = "\033[32m";
const char* const COLOR_WARN = "\033[33m";
const char* const COLOR_ERROR = "\033[31m";
const char* const COLOR_FATAL = "\033[1;31m";

inline const char* getLevelColor(LogLevel level)
{
    switch (level) {
        case LogLevel::Trace:
            return COLOR_TRACE;
        case LogLevel::Debug:
            return COLOR_DEBUG;
        case LogLevel::Info:
            return COLOR_INFO;
        case LogLevel::Warn:
            return COLOR_WARN;
        case LogLevel::Error:
            return COLOR_ERROR;
        case LogLevel::Fatal:
            return COLOR_FATAL;
        case LogLevel::Off:
            return COLOR_RESET;
    }
    return COLOR_RESET;
}

inline void appendLevel(char* buffer, int& pos, int capacity, LogLevel level)
{
    const char* text = "OFF ";
    switch (level) {
        case LogLevel::Trace:
            text = "TRAC";
            break;
        case LogLevel::Debug:
            text = "DEBU";
            break;
        case LogLevel::Info:
            text = "INFO";
            break;
        case LogLevel::Warn:
            text = "WARN";
            break;
        case LogLevel::Error:
            text = "ERRO";
            break;
        case LogLevel::Fatal:
            text = "FATA";
            break;
        case LogLevel::Off:
            text = "OFF ";
            break;
    }
    appendChar(buffer, pos, capacity, '[');
    appendText(buffer, pos, capacity, text);
    appendChar(buffer, pos, capacity, ']');
}

class Logger {
public:
    Logger()
        : write_func(defaultSink)
        , context(nullptr)
        , threshold(LogLevel::Debug)
        , use_color(LOGCOLOR != 0)
    {
    }

    void setSink(WriteFunc func, void* ctx)
    {
        write_func = func;
        context = ctx;
    }

    void setLevel(LogLevel level)
    {
        threshold = level;
    }

    LogLevel getLevel() const
    {
        return threshold;
    }

    void setColor(bool enabled)
    {
        use_color = enabled;
    }

    template<typename... Args>
    void log(LogLevel level, const char* file, int line, const char* format, Args... args)
    {
        if (level < threshold || level == LogLevel::Off || write_func == nullptr) {
            return;
        }

        char buffer[LOGBUFSIZE];
        int pos = 0;

        if (use_color) {
            appendText(buffer, pos, LOGBUFSIZE, getLevelColor(level));
        }
        appendLevel(buffer, pos, LOGBUFSIZE, level);
        if (use_color) {
            appendText(buffer, pos, LOGBUFSIZE, COLOR_RESET);
        }
        appendChar(buffer, pos, LOGBUFSIZE, ' ');
        appendText(buffer, pos, LOGBUFSIZE, file);
        appendChar(buffer, pos, LOGBUFSIZE, ':');
        appendSigned(buffer, pos, LOGBUFSIZE, line);
        appendChar(buffer, pos, LOGBUFSIZE, ' ');
        formatImpl(buffer, pos, LOGBUFSIZE, format, args...);
        appendChar(buffer, pos, LOGBUFSIZE, '\n');
        buffer[pos] = '\0';

        write_func(buffer, pos, context);
    }

private:
    WriteFunc write_func;
    void* context;
    LogLevel threshold;
    bool use_color;
};

#if LOGWINVT
extern "C" {
void* __stdcall GetStdHandle(unsigned long std_handle);
int __stdcall GetConsoleMode(void* handle, unsigned long* mode);
int __stdcall SetConsoleMode(void* handle, unsigned long mode);
}

inline void enableWindowsVt()
{
    void* handle = GetStdHandle(static_cast<unsigned long>(-11));
    unsigned long mode = 0;
    if (handle != nullptr && GetConsoleMode(handle, &mode) != 0) {
        SetConsoleMode(handle, mode | 0x0004UL);
    }
}
#endif

inline Logger& getLogger()
{
    static Logger logger;
#if LOGWINVT
    static bool vt_ready = false;
    if (!vt_ready) {
        enableWindowsVt();
        vt_ready = true;
    }
#endif
    return logger;
}

} // namespace wealdlog

#if !defined(LOGLEVEL)
#define LOGLEVEL 2
#endif

#if LOGLEVEL <= 0
#define LOGTRACE(...) wealdlog::getLogger().log(wealdlog::LogLevel::Trace, __FILE__, __LINE__, __VA_ARGS__)
#else
#define LOGTRACE(...) ((void)0)
#endif

#if LOGLEVEL <= 1
#define LOGDEBUG(...) wealdlog::getLogger().log(wealdlog::LogLevel::Debug, __FILE__, __LINE__, __VA_ARGS__)
#else
#define LOGDEBUG(...) ((void)0)
#endif

#if LOGLEVEL <= 2
#define LOGINFO(...) wealdlog::getLogger().log(wealdlog::LogLevel::Info, __FILE__, __LINE__, __VA_ARGS__)
#else
#define LOGINFO(...) ((void)0)
#endif

#if LOGLEVEL <= 3
#define LOGWARN(...) wealdlog::getLogger().log(wealdlog::LogLevel::Warn, __FILE__, __LINE__, __VA_ARGS__)
#else
#define LOGWARN(...) ((void)0)
#endif

#if LOGLEVEL <= 4
#define LOGERROR(...) wealdlog::getLogger().log(wealdlog::LogLevel::Error, __FILE__, __LINE__, __VA_ARGS__)
#else
#define LOGERROR(...) ((void)0)
#endif

#if LOGLEVEL <= 5
#define LOGFATAL(...) wealdlog::getLogger().log(wealdlog::LogLevel::Fatal, __FILE__, __LINE__, __VA_ARGS__)
#else
#define LOGFATAL(...) ((void)0)
#endif
