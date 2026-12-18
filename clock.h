#include <time.h>
static time_t schedule(time_t now, int h, int m, int delay) {
    if (h < 0 || m < 0 || m > 59 || h > (delay ? 99 : 23))
        return 0;
    if (delay)
        return h || m ? now + h * 3600 + m * 60 : 0;
    struct tm t = *localtime(&now);
    t.tm_hour = h;
    t.tm_min = m;
    t.tm_sec = 0;
    t.tm_isdst = -1;
    time_t x = mktime(&t);
    if (x <= now) {
        t.tm_mday++;
        t.tm_isdst = -1;
        x = mktime(&t);
    }
    return t.tm_hour == h && t.tm_min == m && x > now ? x : 0;
}

static const char *shutdown_command(int force) {
    return force ? "shutdown.exe /s /f /t 0" : "shutdown.exe /s /t 0";
}

static int warning_due(time_t left) {
    return left > 0 && left <= 60;
}
