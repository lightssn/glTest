#include <QApplication>
#include <QFont>
#include <QSurfaceFormat>
#include <cstdio>

#ifdef _WIN32
#include <windows.h>
#endif

#include <FreeImage.h>
#include "mainwindow.h"

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    QApplication app(argc, argv);
    app.setApplicationName("glTest");
    app.setApplicationVersion("1.0");

    QFont f("Microsoft YaHei", 9);
    app.setFont(f);

    FreeImage_Initialise(true);
    printf("[main] FreeImage %s 初始化完成\n", FreeImage_GetVersion());

    //OpenGL上下文
    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    format.setSamples(4);      // 多重采样抗锯齿
    format.setSwapInterval(1);  // 垂直同步
    QSurfaceFormat::setDefaultFormat(format);

    MainWindow window;
    window.show();//主窗口
    int result = app.exec();//事件循环
    FreeImage_DeInitialise();//清理
    return result;
    }
