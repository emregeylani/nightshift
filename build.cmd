@echo off
setlocal
cd /d "%~dp0" || exit /b 1
where zig >nul 2>&1 || (echo Add Zig 0.13.0 to PATH first. & exit /b 1)
zig rc /fo panel.res panel.rc || exit /b 1
zig cc -target x86_64-windows-gnu -Os -s -Wall -Wl,--subsystem,windows app.c panel.res -luser32 -lgdi32 -o Nightshift.exe || exit /b 1
echo Built Nightshift.exe
