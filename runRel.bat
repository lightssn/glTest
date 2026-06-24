@echo off
REM ============================================================
REM glTest 启动脚本
REM 设置 vcpkg DLL 路径后运行程序
REM ============================================================

set VCPKG_DIR=F:\source\vcpkg\installed\x64-windows\bin
set PATH=%VCPKG_DIR%;%PATH%

start "" "%~dp0build\Release\glTest.exe"
