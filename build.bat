@echo off

rem 零痕迹文件粉碎器构建脚本

echo =====================================
echo       零痕迹文件粉碎器构建脚本       
echo =====================================
echo.

rem 检查是否安装了CMake
where cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo 错误: 未找到CMake，请先安装CMake 3.14或更高版本
    echo 下载地址: https://cmake.org/download/
    pause
    exit /b 1
)

rem 创建构建目录
if not exist "build" mkdir build
cd build

echo 正在生成构建文件...
cmake .. -G "Visual Studio 17 2022" -A x64
if %errorlevel% neq 0 (
    echo 错误: CMake生成失败
    cd ..
    pause
    exit /b 1
)

echo 正在构建项目...
cmake --build . --config Release
if %errorlevel% neq 0 (
    echo 错误: 构建失败
    cd ..
    pause
    exit /b 1
)

echo.
echo 构建成功！
echo 可执行文件位置: build\Release\zero_trace.exe
echo.
echo 正在复制可执行文件到根目录...
if exist "Release\zero_trace.exe" copy "Release\zero_trace.exe" "..\zero_trace.exe"

cd ..
echo.
echo =====================================
echo 构建完成！
echo =====================================
echo 使用方法:

echo zero_trace destroy [文件/目录路径] [算法类型]
echo 算法类型: 1=快速 2=随机 3=DoD标准(最安全)
echo.
pause