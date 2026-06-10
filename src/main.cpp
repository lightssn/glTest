#include <QApplication>
#include <QSurfaceFormat>
#include <cstdio>

// Windows 控制台 UTF-8 编码 (显示中文)
#ifdef _WIN32
#include <windows.h>
#endif

#include <FreeImage.h>
#include "mainwindow.h"

// ============================================================
// 程序入口
//
// 架构概览:
//   ┌─────────────────────────────────────────────────────┐
//   │  MainWindow (QMainWindow)                          │
//   │  ├── GLWidget (QOpenGLWidget)                      │
//   │  │   ├── Shader (着色器编译与管理)                  │
//   │  │   ├── Texture (OpenGL纹理对象)                   │
//   │  │   ├── TextureFactory (工厂模式: 创建纹理)         │
//   │  │   └── CubeRenderStrategy (策略模式: 立方体渲染)    │
//   │  └── 控制面板 (纹理加载按钮 + 缩放滑块)              │
//   └─────────────────────────────────────────────────────┘
//
// 设计模式:
//   • 单例模式 (Singleton): GLFunctions - 全局OpenGL函数访问点
//   • 工厂模式 (Factory):   TextureFactory - 统一纹理创建接口
//   • 策略模式 (Strategy):  RenderStrategy - 可替换的渲染算法
//
// 学习目标:
//   1. 可编程管线: 顶点着色器 → 片段着色器
//   2. MVP矩阵变换: 模型 → 视图 → 投影
//   3. 纹理映射与光照
//   4. OpenGL 3.3 Core Profile
// ============================================================

int main(int argc, char* argv[]) {
    // Windows 控制台设置 UTF-8 编码以正确显示中文
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    // 创建 Qt 应用程序
    QApplication app(argc, argv);
    app.setApplicationName("glTest");
    app.setApplicationVersion("1.0");

    // ---- 初始化 FreeImage 库 ----
    FreeImage_Initialise(true);
    printf("[main] FreeImage %s 初始化完成\n", FreeImage_GetVersion());

    // ---- 设置全局 OpenGL 格式 ----
    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    format.setSamples(4);      // 多重采样抗锯齿
    format.setSwapInterval(1);  // 垂直同步
    QSurfaceFormat::setDefaultFormat(format);

    // ---- 创建并显示主窗口 ----
    MainWindow window;
    window.show();

    // ---- 运行事件循环 ----
    int result = app.exec();

    // ---- 清理 FreeImage ----
    FreeImage_DeInitialise();

    return result;
}
