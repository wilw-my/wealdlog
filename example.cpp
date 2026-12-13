#include "wealdlog.h"

void uartSink(const char* data, int length, void* context)
{
    (void)context;
    (void)data;
    (void)length;
    // Replace with UART_Write(data, length) on target hardware.
}

int main() {
    wealdlog::getLogger().setLevel(wealdlog::LogLevel::Trace);

    int max_count = 12;
    const char* device_name = "thermometer";
    bool is_ready = true;
    float ratio = 3.125f;

    LOGTRACE("trace max_count={}", max_count);
    LOGDEBUG("debug device={} max_count={}", device_name, max_count);
    LOGINFO("info device={} ready={} ratio={}", device_name, is_ready, ratio);
    LOGWARN("warn threshold overflow value={}", -42);
    LOGERROR("error code={} pointer={}", -7, static_cast<void*>(&max_count));
    LOGFATAL("fatal shutdown");

    wealdlog::getLogger().setSink(uartSink, nullptr);
    LOGINFO("this line goes to the custom sink");

    return 0;
}
