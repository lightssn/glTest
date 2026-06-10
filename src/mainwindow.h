#pragma once

#include <QMainWindow>

class QSlider;
class QPushButton;
class QLabel;
class GLWidget;

// ============================================================
// 主窗口 - 应用的主界面
//
// 布局:
//   +------------------------------------------+
//   |  主窗口标题: "当前FPS: 60"               |
//   +----------------------------+-------------+
//   |                            | 纹理控制     |
//   |   OpenGL 渲染窗口          | [加载纹理..] |
//   |   (QOpenGLWidget)          |             |
//   |   旋转立方体               | 缩放控制     |
//   |                            | ──●─────    |
//   +----------------------------+-------------+
// ============================================================

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

public slots:
    // 更新窗口标题为当前 FPS
    void updateFpsTitle(int fps);

private:
    GLWidget*    m_glWidget    = nullptr;
    QSlider*     m_scaleSlider = nullptr;
    QPushButton* m_loadTexBtn  = nullptr;
    QLabel*      m_scaleLabel  = nullptr;
};
