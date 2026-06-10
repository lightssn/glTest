cmake_minimum_required(VERSION 3.14)
project(glTest LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)   # Qt 元对象编译 (Q_OBJECT 宏)
set(CMAKE_AUTOUIC ON)   # Qt UI 文件编译 (.ui → ui_*.h)

# MSVC 处理 UTF-8 编码的中文注释
if(MSVC)
    add_compile_options(/utf-8)
endif()

# ============================================================
# 使用 vcpkg 管理第三方库
# 配置方式: cmake --preset default
# 依赖: Qt5 (Widgets + OpenGL), FreeImage (图像加载)
# ============================================================

find_package(Qt5 REQUIRED COMPONENTS Widgets OpenGL)
find_package(FreeImage REQUIRED)

add_executable(glTest
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.ui     # Qt Designer UI 文件
    src/glwidget.cpp
    src/texture.cpp
    src/texturefactory.cpp
    src/cuberenderstrategy.cpp
)

target_include_directories(glTest PRIVATE src)
target_link_libraries(glTest PRIVATE
    Qt5::Widgets
    Qt5::OpenGL
    freeimage::FreeImage
)
