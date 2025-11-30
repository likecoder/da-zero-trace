@echo off
REM Zero-Trace File Shredder Build Script for Windows

setlocal enabledelayedexpansion

REM 检查是否安装了CMake
cmake --version >nul 2>&1
if %errorlevel% neq 0 (
    echo Error: CMake is not installed or not in the system PATH.
    echo Please install CMake 3.10 or higher and add it to the system PATH.
    pause
    exit /b 1
)

REM 检查是否存在Visual Studio
where devenv >nul 2>&1
if %errorlevel% neq 0 (
    echo Error: Visual Studio is not installed or not in the system PATH.
    echo Please install Visual Studio 2019 or higher with C++ support.
    pause
    exit /b 1
)

REM 创建构建目录
if not exist "build" (
    mkdir build
)

cd build

REM 生成Visual Studio解决方案
cmake .. -G "Visual Studio 16 2019" -A x64
if %errorlevel% neq 0 (
    echo Error: Failed to generate Visual Studio solution.
    pause
    exit /b 1
)

REM 构建项目
cmake --build . --config Release
if %errorlevel% neq 0 (
    echo Error: Failed to build the project.
    pause
    exit /b 1
)

REM 检查是否生成了可执行文件
if not exist "Release\zero-trace.exe" (
    echo Error: Failed to generate zero-trace.exe.
    pause
    exit /b 1
)

REM 复制可执行文件到项目根目录
copy "Release\zero-trace.exe" "..\"
if %errorlevel% neq 0 (
    echo Error: Failed to copy zero-trace.exe to project root directory.
    pause
    exit /b 1
)

cd ..

REM 清理构建目录（可选）
REM rmdir /s /q build

echo Build completed successfully!

echo Zero-Trace File Shredder executable is located at: %cd%\zero-trace.exe

pause
