#pragma once

/*
 * wealdLog - one easy C++ log lib
 * Single header, C++11, freestanding friendly.
 * Licensed under MIT.
 */

#if !defined(LOGTOFILE)
#define LOGTOFILE 0
#endif

#if !defined(LOGFILEPATHSIZE)
#define LOGFILEPATHSIZE 260
#endif

#if defined(LOGHOSTED) || LOGTOFILE
#include <cstdio>
#endif

#if LOGTOFILE
#include <ctime>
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

#if LOGTOFILE
inline int getDayKey()
{
    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);
    if (local == nullptr) {
        return 0;
    }
    return (local->tm_year + 1900) * 10000 + (local->tm_mon + 1) * 100 + local->tm_mday;
}

inline void buildDailyPath(char* path, int capacity, const char* directory, int day_key)
{
    int pos = 0;
    if (directory != nullptr && directory[0] != '\0') {
        appendText(path, pos, capacity, directory);
        int dir_length = 0;
        while (directory[dir_length] != '\0') {
            dir_length++;
        }
        char last = directory[dir_length - 1];
        if (last != '/' && last != '\\') {
#if defined(_WIN32)
            appendChar(path, pos, capacity, '\\');
#else
            appendChar(path, pos, capacity, '/');
#endif
        }
    }

    int year = day_key / 10000;
    int month = (day_key / 100) % 100;
    int day = day_key % 100;
    appendUnsigned(path, pos, capacity, static_cast<unsigned long long>(year), 10);
    appendChar(path, pos, capacity, '-');
    if (month < 10) {
        appendChar(path, pos, capacity, '0');
    }
    appendUnsigned(path, pos, capacity, static_cast<unsigned long long>(month), 10);
    appendChar(path, pos, capacity, '-');
    if (day < 10) {
        appendChar(path, pos, capacity, '0');
    }
    appendUnsigned(path, pos, capacity, static_cast<unsigned long long>(day), 10);
    appendText(path, pos, capacity, ".log");
    path[pos] = '\0';
}

inline void writeCleanFile(const char* data, int length, std::FILE* file)
{
    if (file == nullptr) {
        return;
    }
    int segment_start = 0;
    int index = 0;
    while (index < length) {
        if (data[index] == '\033' && index + 1 < length && data[index + 1] == '[') {
            if (index > segment_start) {
                std::fwrite(data + segment_start, 1, static_cast<unsigned int>(index - segment_start), file);
            }
            index += 2;
            while (index < length && data[index] != 'm') {
                index++;
            }
            if (index < length) {
                index++;
            }
            segment_start = index;
        } else {
            index++;
        }
    }
    if (length > segment_start) {
        std::fwrite(data + segment_start, 1, static_cast<unsigned int>(length - segment_start), file);
    }
    std::fflush(file);
}
#endif

class Logger {
public:
    Logger()
        : write_func(defaultSink)
        , context(nullptr)
        , threshold(LogLevel::Debug)
        , use_color(LOGCOLOR != 0)
#if LOGTOFILE
        , log_file(nullptr)
        , log_day(0)
        , echo_console(true)
#endif
    {
#if LOGTOFILE
        log_directory[0] = '\0';
        setLogFile();
#endif
    }

#if LOGTOFILE
    ~Logger()
    {
        closeLogFile();
    }
#endif

    void setSink(WriteFunc func, void* ctx)
    {
        write_func = func;
        context = ctx;
    }

#if LOGTOFILE
    bool setLogFile(const char* directory = nullptr, bool echo = true)
    {
        int pos = 0;
        log_directory[0] = '\0';
        if (directory != nullptr) {
            appendText(log_directory, pos, LOGFILEPATHSIZE, directory);
            log_directory[pos] = '\0';
        }
        echo_console = echo;
        closeLogFile();
        int today = getDayKey();
        log_file = openDailyFile(log_directory, today);
        if (log_file != nullptr) {
            log_day = today;
        }
        return log_file != nullptr;
    }

    void closeLogFile()
    {
        if (log_file != nullptr) {
            std::fclose(log_file);
            log_file = nullptr;
        }
        log_day = 0;
    }
#endif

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

#if LOGTOFILE
        if (log_file != nullptr) {
            if (echo_console) {
                write_func(buffer, pos, context);
            }
            ensureDailyFile();
            writeCleanFile(buffer, pos, log_file);
        } else {
            write_func(buffer, pos, context);
        }
#else
        write_func(buffer, pos, context);
#endif
    }

private:
#if LOGTOFILE
    std::FILE* openDailyFile(const char* directory, int day_key)
    {
        char path[LOGFILEPATHSIZE];
        buildDailyPath(path, LOGFILEPATHSIZE, directory, day_key);
        return std::fopen(path, "ab");
    }

    void ensureDailyFile()
    {
        int today = getDayKey();
        if (today == log_day) {
            return;
        }
        std::FILE* next = openDailyFile(log_directory, today);
        if (next == nullptr) {
            return;
        }
        if (log_file != nullptr) {
            std::fclose(log_file);
        }
        log_file = next;
        log_day = today;
    }
#endif

    WriteFunc write_func;
    void* context;
    LogLevel threshold;
    bool use_color;
#if LOGTOFILE
    std::FILE* log_file;
    int log_day;
    bool echo_console;
    char log_directory[LOGFILEPATHSIZE];
#endif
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
