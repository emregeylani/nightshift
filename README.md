# Nightshift

A small native Win32 utility for Windows 11 x64. Schedule a shutdown, black out one monitor, or keep your PC awake. Once built, the application runs as a single executable. No installer, .NET, or Python is required.

## Download

[![Download for Windows](https://img.shields.io/badge/Download-Windows_11_x64-0078D4?style=for-the-badge&logo=windows)](https://github.com/emregeylani/nightshift/releases/download/v1.0.0/Nightshift.zip)

Portable executable. No installation, .NET or Python required.

1. Download the ZIP file.
2. Extract Nightshift.exe.
3. Run and enjoy.

## Build on Windows 11

1. Download [Zig 0.13.0](https://ziglang.org/download/#release-0.13.0) for Windows x86_64 and extract it.
2. Open PowerShell in the directory containing this README. Add the folder containing zig.exe to PATH for this session. Adjust the example path to match your installation.
3. Run the following commands.

```powershell
$env:Path = "C:\Tools\zig-windows-x86_64-0.13.0;$env:Path"
zig version
.\build.cmd
```

Check that the version is 0.13.0. The build compiles the dialog and manifest into panel.res, then links the application against User32 and GDI32. The output is Nightshift.exe in the project directory. Only that file is needed to run the app. Local builds are unsigned.

## Cross-compile on Linux

Install Zig 0.13.0 for your host, put zig on PATH and run these commands from the project directory.

```sh
sh build.sh
file Nightshift.exe
```

The target is a 64-bit Windows GUI executable. Both build scripts use the same compiler flags.

## Usage

| Control | Behavior |
| --- | --- |
| At (24h) | Enter local hours and minutes. A time that has already arrived schedules tomorrow. |
| In | Set a delay from 00:01 through 99:59. The countdown uses the system clock. |
| Cancel | Clear the pending shutdown before it fires. |
| Black out | Select a display and cover it with a black window. The monitor stays powered. |
| Restore | Press **Ctrl + Alt + B**, double-click the black window, or click Restore. |
| Keep awake | Request that Windows prevent idle sleep and display timeout. Temporarily disable the screen saver if active. |

Minimize the app to keep tasks running. Closing it cancels the timer, removes the overlay and attempts to restore the previous screen saver setting. Settings and schedules do not persist across launches.

### Operational notes

- Save your work first. At the deadline Nightshift starts Windows shutdown.exe with `/s /t 0`. It does not force applications to close. Unsaved documents or Windows policy can block shutdown.
- A pending timer requests protection from idle sleep. It cannot wake a manually suspended PC. If the timer is more than 60 seconds overdue when checked, shutdown is skipped.
- Blackout covers one display at a time. Display configuration changes clear the overlay. The overlay is not a privacy lock. If another application owns the restore shortcut, blackout will not start.
- Keep awake does not override enforced lock policies. The screen saver change is session-wide. Exit normally so Nightshift can restore it. After a crash or forced termination, check the Windows screen saver settings.

## Tests

The unit tests exercise scheduling only. They never invoke shutdown. A successful run exits with code 0 and no output.

Windows PowerShell with Zig on PATH:

```powershell
zig cc test.c -o clock-test.exe
.\clock-test.exe
$LASTEXITCODE
```

Linux:

```sh
cc test.c -o clock-test
./clock-test
```

Tests cover midnight rollover, invalid inputs and all 5,999 valid minute delays. For a Windows smoke test, schedule a five-minute delay and cancel it immediately. Test both restore methods on each monitor and toggle Keep awake off before exiting.

## Source layout

- **app.c** — Win32 dialog, monitor enumeration, overlay, power management and shutdown request.
- **clock.h** — time validation and deadline calculation.
- **nightshift.ico** — embedded multi-resolution icon for Explorer and the app window.
- **panel.rc** and **theme.xml** — dialog resources and common controls manifest.
- **test.c** — standalone scheduling tests.
- **build.cmd** and **build.sh** — Windows and Linux build scripts.
