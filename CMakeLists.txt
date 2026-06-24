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

find_package(Qt5 REQUIRED COMPONENTS Widgets OpenGL)
find_package(FreeImage REQUIRED)

add_executable(glTest
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.ui     # Qt Designer UI 文件
    src/glwidget.cpp
    src/texture.cpp
    src/cuberenderstrategy.cpp
)

target_include_directories(glTest PRIVATE src)
target_link_libraries(glTest PRIVATE
    Qt5::Widgets
    Qt5::OpenGL
)
if(WIN32)
target_link_libraries(glTest PRIVATE
	freeimage::FreeImage
)
else()
target_link_libraries(glTest PRIVATE
	FreeImage::FreeImage
)
endif()

# 部署 style.qss 到可执行文件同级目录（开发调试用）
configure_file(${CMAKE_SOURCE_DIR}/src/style.qss ${CMAKE_BINARY_DIR}/style.qss COPYONLY)
# CMake 多配置生成器（如 VS）会将 exe 放在 ${CMAKE_BINARY_DIR}/$(Configuration)/
# 因此添加 post-build 命令拷贝到构建输出目录
add_custom_command(TARGET glTest POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_BINARY_DIR}/style.qss
        $<TARGET_FILE_DIR:glTest>/style.qss)
