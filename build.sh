#!/bin/sh
# Builds FastMines.exe with MSYS2 UCRT64 g++ (same flags as build.bat).
set -e
cd "$(dirname "$0")"
g++ -std=c++17 -O2 -s -Wall -Wextra -Wno-unused-function -Wno-missing-field-initializers \
    -fno-exceptions -fno-rtti -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-math-errno \
    -fno-tree-loop-distribute-patterns -nostdlib -nostartfiles -e fmEntry -Wl,--subsystem,windows \
    src/main.cpp -o FastMines.exe \
    -lgdi32 -luser32 -ladvapi32 -lkernel32 -lwinmm -lshell32 -lole32 -luuid -lmfuuid -lgcc
echo "Built FastMines.exe"
