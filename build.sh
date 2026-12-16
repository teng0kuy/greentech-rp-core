#!/bin/sh
# Build x64 proxy DLL for Greentech RP (imm32.dll).
# Toolchain in this VM: /home/agent/mingw64/usr/bin
set -e
cd "$(dirname "$0")"
if [ -d /home/agent/mingw64/usr/bin ]; then
    PATH="/home/agent/mingw64/usr/bin:$PATH"
    export PATH
    if [ ! -x /home/agent/mingw64/usr/bin/x86_64-w64-mingw32-gcc ] && \
       [ -x /home/agent/mingw64/usr/bin/x86_64-w64-mingw32-gcc-win32 ]; then
        ln -sf x86_64-w64-mingw32-gcc-win32 /home/agent/mingw64/usr/bin/x86_64-w64-mingw32-gcc 2>/dev/null || true
    fi
fi
make "$@"
