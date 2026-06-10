#pragma once

#include <QMainWindow>

class QSlider;
class QPushButton;
class QLabel;
class GLWidget;

// ============================================================
// 主窗口 - 沉浸式暗黑风格
//
// 特性:
//   • 无边框窗口 + 自定义标题栏（沉浸式）
//   • 暗黑主题 QSS 全局美化
//   • 左侧 OpenGL 渲染 | 右侧控制面板（来自 .ui 文件）
//   • 实时 FPS 显示在标题栏
// ============================================================

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

public slots:
    void updateFpsTitle(int fps);  // 更新标题栏 FPS
    void updateScaleLabel(int val); // 更新缩放百分比文字

private:
    void setupStyleSheets();       // 加载暗黑主题样式
    void setupTitleBar();          // 标题栏事件
    bool eventFilter(QObject* obj, QEvent* event) override;  // 标题栏拖拽
#ifdef _WIN32
    bool nativeEvent(const QByteArray& eventType, void* message,
                     long* result) override;  // Windows 窗口边缘调整大小
#endif

    // .ui 中定义的控件（由 setupUi() 创建）
    GLWidget*    m_glWidget    = nullptr;
    QSlider*     m_scaleSlider = nullptr;
    QPushButton* m_loadTexBtn  = nullptr;
    QPushButton* m_removeTexBtn = nullptr;
    QPushButton* m_toggleRotBtn = nullptr;
    QPushButton* m_viewToggleBtn = nullptr;
    QPushButton* m_minBtn      = nullptr;
    QPushButton* m_closeBtn    = nullptr;
    QLabel*      m_scaleLabel  = nullptr;
    QLabel*      m_fpsLabel    = nullptr;

    // 标题栏拖拽
    bool   m_dragging = false;
    QPoint m_dragStart;
};
