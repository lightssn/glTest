@echo off
REM ============================================================
REM glTest 启动脚本
REM 设置 vcpkg DLL 路径后运行程序
REM ============================================================

set QT_DIR=C:\Qt\6.8.3\msvc2022_64\bin
set VCPKG_DIR=F:\source\vcpkg\installed\x64-windows\bin
set PATH=%QT_DIR%;%VCPKG_DIR%;%PATH%

start "" "%~dp0build\Debug\glTest.exe"
