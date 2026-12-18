#include "displays.h"
#include <string.h>
#include "clock.h"
#include <assert.h>
int main() {
    for (int n = 1; n <= 32; ++n) {
        for (int k = -1; k <= n + 1; ++k) {
            int matches = 0;
            for (int i = 0; i < n; ++i)
                matches += selected_display(k, i, n);
            assert(matches == (k == n ? n : k >= 0 && k < n ? 1 : 0));
        }
    }
    assert(!selected_display(0, 0, 0));
    assert(!strcmp(shutdown_command(0), "shutdown.exe /s /t 0"));
    assert(!strcmp(shutdown_command(1), "shutdown.exe /s /f /t 0"));
    assert(!warning_due(61) && warning_due(60) && warning_due(1) && !warning_due(0));
    struct tm midnight = {.tm_year = 124, .tm_mon = 0, .tm_mday = 1, .tm_isdst = -1};
    time_t n = mktime(&midnight);
    assert(n != (time_t)-1);
    assert(schedule(n, 0, 0, 0) == n + 86400);
    assert(schedule(n, 23, 59, 0) == n + 86340);
    assert(schedule(n + 86399, 0, 0, 0) == n + 86400);
    assert(schedule(n, 1, 30, 1) == n + 5400);
    assert(!schedule(n, 0, 0, 1) && !schedule(n, 24, 0, 0) && !schedule(n, 1, 60, 1));
    for (int i = 1; i < 6000; i++)
        assert(schedule(n, i / 60, i % 60, 1) == n + i * 60);
}
