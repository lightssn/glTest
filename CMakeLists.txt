cmake_minimum_required(VERSION 3.14)
project(glTest LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

# MSVC 处理 UTF-8 编码的中文注释
if(MSVC)
    add_compile_options(/utf-8)
endif()

#优先查找Qt6
find_package(Qt6 QUIET COMPONENTS Widgets OpenGL OpenGLWidgets)
if(Qt6_FOUND)
    set(QT_VERSION_MAJOR 6)
    set(QT_LIBS
        Qt6::Widgets
        Qt6::OpenGL
        Qt6::OpenGLWidgets
    )
else()
    find_package(Qt5 REQUIRED COMPONENTS Widgets OpenGL)
    set(QT_VERSION_MAJOR 5)
    set(QT_LIBS
        Qt5::Widgets
        Qt5::OpenGL
    )
endif()

find_package(FreeImage REQUIRED)

add_executable(glTest
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.ui
    src/glwidget.cpp
    src/texture.cpp
    src/cuberenderstrategy.cpp
)

target_include_directories(glTest PRIVATE src)

target_link_libraries(glTest PRIVATE ${QT_LIBS})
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
