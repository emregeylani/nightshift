#include <windows.h>
#include <stdio.h>
#include "clock.h"
#include "displays.h"
static HWND dlg, covers[32];
static int covered;
static HINSTANCE inst;
static RECT screens[32];
static int count;
static BOOL awake, restoreSaver;
static time_t due;
#define item(n) GetDlgItem(dlg, n)
#define label(n, s) SetDlgItemTextA(dlg, n, s)
#define send(n, msg, w, l) SendDlgItemMessageA(dlg, n, msg, w, (LPARAM)(l))
static void warn(const char *s) { MessageBoxA(dlg, s, "Nightshift", MB_ICONWARNING); }
static BOOL CALLBACK add(HMONITOR mon, HDC dc, LPRECT r, LPARAM p) {
    MONITORINFOEXA i = {.cbSize = sizeof(i)};
    if (GetMonitorInfoA(mon, (MONITORINFO *)&i)) {
        char buf[128];
        snprintf(buf, sizeof buf, "%s    %ld x %ld%s", i.szDevice + 4, r->right - r->left,
                 r->bottom - r->top, i.dwFlags & 1 ? "    (primary)" : "");
        screens[count++] = *r;
        send(20, CB_ADDSTRING, 0, buf);
    }
    return count < 32;
}
static void showAll(void) {
    if (covered) {
        UnregisterHotKey(dlg, 1);
        while (covered) {
            HWND w = covers[--covered];
            covers[covered] = NULL;
            DestroyWindow(w);
        }
    }
    label(21, "Black out");
    EnableWindow(item(20), TRUE);
}
static LRESULT CALLBACK black(HWND w, UINT msg, WPARAM a, LPARAM b) {
    if (msg == WM_LBUTTONDBLCLK || msg == WM_CLOSE || (msg == WM_KEYDOWN && a == VK_ESCAPE)) {
        showAll();
        return 0;
    }
    if (msg == WM_SETCURSOR) {
        SetCursor(NULL);
        return TRUE;
    }
    return DefWindowProcA(w, msg, a, b);
}
static void toggle(void) {
    if (covered) {
        showAll();
        return;
    }
    int k = send(20, CB_GETCURSEL, 0, 0);
    if (!count || k < 0 || k > count)
        return;
    if (!RegisterHotKey(dlg, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'B')) {
        warn("Ctrl + Alt + B is in use. Free the shortcut before blackout.");
        return;
    }
    // Build the full set before showing any overlay.
    for (int i = 0; i < count; ++i) {
        if (!selected_display(k, i, count))
            continue;
        RECT r = screens[i];
        HWND w = CreateWindowExA(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "Shade", "", WS_POPUP,
                                 r.left, r.top, r.right - r.left, r.bottom - r.top,
                                 NULL, NULL, inst, NULL);
        if (!w) {
            if (!covered)
                UnregisterHotKey(dlg, 1);
            showAll();
            warn("Cannot cover the selected displays.");
            return;
        }
        covers[covered++] = w;
    }
    label(21, "Restore");
    EnableWindow(item(20), FALSE);
    for (int i = 0; i < covered; ++i) {
        ShowWindow(covers[i], i ? SW_SHOWNOACTIVATE : SW_SHOW);
        UpdateWindow(covers[i]);
    }
}
static void power(void) {
    EXECUTION_STATE flags = ES_CONTINUOUS;
    if (awake || due)
        flags |= ES_SYSTEM_REQUIRED;
    if (awake)
        flags |= ES_DISPLAY_REQUIRED;
    BOOL ok = SetThreadExecutionState(flags) != 0;
    if (!awake && restoreSaver && SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, TRUE, NULL, 0))
        restoreSaver = FALSE;
    label(31, !ok                      ? "Power request failed"
              : !awake && restoreSaver ? "Could not restore screen saver"
              : awake                  ? "Sleep and display idle timers blocked"
              : due                    ? "Preventing idle sleep until shutdown"
                                       : "Normal power settings");
}
static BOOL warning, forceMode;

static void setWarning(BOOL active) {
    if (warning == active)
        return;
    warning = active;
    EnableWindow(item(21), !active);
    EnableWindow(item(17), active);
    if (active) {
        showAll();
        ShowWindow(dlg, SW_RESTORE);
        label(104, forceMode ? "FORCED SHUTDOWN SOON. Save your work now. Apps will close without prompting."
                             : "Shutdown soon. Save your work now or choose Cancel or +10 min.");
    } else {
        label(104, "Minimize to keep running. Closing cancels all tasks.");
    }
    SetWindowPos(dlg, active ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (!active)
        SetWindowTextA(dlg, "Nightshift");
}

static void syncControls(void) {
    for (int j = 10; j <= 12; ++j)
        EnableWindow(item(j), !due);
    EnableWindow(item(15), !due);
    EnableWindow(item(16), !due);
    if (!due) {
        setWarning(FALSE);
    }
    label(13, due ? "Cancel" : "Schedule");
    power();
}

static void tick(void) {
    if (!due)
        return;
    time_t left = due - time(NULL);
    if (left > 0) {
        setWarning(warning_due(left) && IsDlgButtonChecked(dlg, 16) == BST_CHECKED);
        char s[128], d[50];
        if (warning) {
            snprintf(s, sizeof s, "%s in %lld seconds", forceMode ? "Forced shutdown" : "Shutdown",
                     (long long)left);
            SetWindowTextA(dlg, s);
        }
        strftime(d, sizeof d, "%d %b %H:%M:%S", localtime(&due));
        snprintf(s, sizeof s, "%s     |     %02lld:%02lld:%02lld remaining", d,
                 (long long)left / 3600, (long long)left / 60 % 60, (long long)left % 60);
        label(14, s);
        return;
    }
    due = 0;
    syncControls();
    showAll();
    if (left < -60) {
        label(14, "Missed shutdown skipped");
        return;
    }
    char path[MAX_PATH + 20];
    UINT n = GetSystemDirectoryA(path, MAX_PATH);
    if (!n || n >= MAX_PATH) {
        label(14, "System directory unavailable");
        return;
    }
    strcpy(path + n, "\\shutdown.exe");
    STARTUPINFOA si = {.cb = sizeof(si)};
    PROCESS_INFORMATION pi = {0};
    char args[64];
    snprintf(args, sizeof args, "%s", shutdown_command(forceMode));
    if (CreateProcessA(path, args, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        label(14, "Shutdown requested");
    } else
        label(14, "Shutdown request failed");
}
static INT_PTR CALLBACK panel(HWND w, UINT msg, WPARAM a, LPARAM b) {
    switch (msg) {
    case WM_INITDIALOG:
        dlg = w;
        CheckDlgButton(w, 15, BST_CHECKED);
        CheckDlgButton(w, 16, BST_CHECKED);
        // Shared handles remain valid for the lifetime of the process.
        for (int small = 0; small <= 1; ++small) {
            int width = GetSystemMetrics(small ? SM_CXSMICON : SM_CXICON);
            int height = GetSystemMetrics(small ? SM_CYSMICON : SM_CYICON);
            HICON icon = (HICON)LoadImageA(inst, MAKEINTRESOURCEA(201), IMAGE_ICON,
                                           width, height, LR_SHARED);
            if (icon)
                SendMessageA(w, WM_SETICON, small ? ICON_SMALL : ICON_BIG, (LPARAM)icon);
        }
        send(10, CB_ADDSTRING, 0, "At (24h)");
        send(10, CB_ADDSTRING, 0, "In");
        send(10, CB_SETCURSEL, 0, 0);
        send(11, EM_SETLIMITTEXT, 2, 0);
        send(12, EM_SETLIMITTEXT, 2, 0);
        label(11, "23");
        label(12, "00");
        if (!SetTimer(w, 1, 500, NULL)) {
            EndDialog(w, 0);
            return TRUE;
        }
    case WM_DISPLAYCHANGE:
        showAll();
        count = 0;
        send(20, CB_RESETCONTENT, 0, 0);
        EnumDisplayMonitors(NULL, NULL, add, 0);
        if (count)
            send(20, CB_ADDSTRING, 0, "All");
        send(20, CB_SETCURSEL, 0, 0);
        return TRUE;
    case WM_HOTKEY:
        showAll();
        return TRUE;
    case WM_TIMER:
        tick();
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(a)) {
        case 13:
            if (due) {
                due = 0;
                label(14, "Shutdown canceled");
            } else {
                BOOL x, y;
                int h = GetDlgItemInt(w, 11, &x, FALSE), m = GetDlgItemInt(w, 12, &y, FALSE);
                if (!x || !y ||
                    !(due = schedule(time(NULL), h, m, send(10, CB_GETCURSEL, 0, 0) == 1))) {
                    warn("Enter a valid 24-hour time or a delay of 00:01 to 99:59.");
                    return TRUE;
                }
            }
            forceMode = due && IsDlgButtonChecked(w, 15) == BST_CHECKED;
            syncControls();
            tick();
            return TRUE;
        case 17:
            if (due && warning) {
                due += 600;
                tick();
            }
            return TRUE;
        case 21:
            toggle();
            return TRUE;
        case 30: {
            awake = IsDlgButtonChecked(w, 30) == BST_CHECKED;
            BOOL active = FALSE;
            if (awake) {
                BOOL known = SystemParametersInfoA(SPI_GETSCREENSAVEACTIVE, 0, &active, 0);
                if (active && SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, FALSE, NULL, 0))
                    restoreSaver = TRUE;
                else if (!known || active)
                    warn("Screen saver could not be disabled. Power requests will still be made.");
            }
            power();
            return TRUE;
        }
        case IDCANCEL:
            if (covered)
                showAll();
            return TRUE;
        }
        break;
    case WM_ENDSESSION:
        if (!a)
            break;
    case WM_CLOSE:
        due = 0;
        awake = FALSE;
        power();
        showAll();
        EndDialog(w, 0);
        return TRUE;
    }
    return FALSE;
}
int WINAPI WinMain(HINSTANCE h, HINSTANCE old, LPSTR cmd, int mode) {
    HANDLE mutex = CreateMutexA(NULL, FALSE, "Local\\Nightshift_EA75");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        warn("Nightshift is already running.");
        return 0;
    }
    inst = h;
    SetProcessDPIAware();
    WNDCLASSA c = {.style = CS_DBLCLKS,
                   .lpfnWndProc = black,
                   .hInstance = h,
                   .hbrBackground = GetStockObject(BLACK_BRUSH),
                   .lpszClassName = "Shade"};
    if (!RegisterClassA(&c) || DialogBoxA(h, MAKEINTRESOURCEA(100), NULL, panel) == -1)
        warn("Cannot open Nightshift.");
    return 0;
}
