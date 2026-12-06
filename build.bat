@echo off
cd /d "%~dp0"
g++ -std=c++17 -O2 -s -fno-exceptions -fno-rtti -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-math-errno -fno-tree-loop-distribute-patterns -nostdlib -nostartfiles -e fmEntry -Wl,--subsystem,windows src\main.cpp -o FastMines.exe -lgdi32 -luser32 -ladvapi32 -lkernel32 -lwinmm -lshell32 -lole32 -luuid -lmfuuid -lgcc
if errorlevel 1 (echo Build failed & exit /b 1)
echo Built FastMines.exe
