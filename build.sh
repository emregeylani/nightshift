#!/bin/sh
set -eu
cd "$(dirname "$0")"
zig rc /fo panel.res panel.rc
zig cc -target x86_64-windows-gnu -Os -s -Wall -Wl,--subsystem,windows app.c panel.res -luser32 -lgdi32 -o Nightshift.exe
