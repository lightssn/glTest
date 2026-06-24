@echo off
REM ============================================================
REM glTest 构建脚本
REM 使用 Visual Studio 2022 + vcpkg 构建
REM ============================================================

cd /d "%~dp0"

echo 正在配置 CMake (Visual Studio 17 2022)...
cmake -S . -B build-vs -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_TOOLCHAIN_FILE=F:/source/vcpkg/scripts/buildsystems/vcpkg.cmake

echo 正在构建...
cmake --build build-vs --config Release

echo.
echo 构建完成！运行方式：
echo   1. 双击 run.bat
echo   2. 或: set PATH=F:\source\vcpkg\installed\x64-windows\bin;%%PATH%% ^&^& build-vs\Release\glTest.exe
pause
