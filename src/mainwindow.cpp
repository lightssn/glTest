#include "mainwindow.h"
#include "glwidget.h"
#include "ui_mainwindow.h"  // 由 AUTOUIC 从 mainwindow.ui 生成

#include <QFileDialog>
#include <QMouseEvent>
#include <QApplication>

// Windows 暗黑标题栏 API
#ifdef _WIN32
#include <windows.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#endif

// ============================================================
// MainWindow 实现
//
// 布局 (来自 .ui):
//   MainWindow (FramelessWindowHint)
//   └── centralWidget (QVBoxLayout)
//       ├── titleBar (自定义 38px, 可拖拽)
//       └── contentArea (QHBoxLayout)
//           ├── GLWidget (OpenGL 渲染)
//           └── controlPanel (控制按钮)
// ============================================================

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    // ---- 1. 无边框窗口 ----
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowMinimizeButtonHint);

    // ---- 2. 从 .ui 加载布局 ----
    auto* ui = new Ui::MainWindow;
    ui->setupUi(this);

    // 获取 .ui 中的控件指针
    m_glWidget    = ui->glWidget;
    m_scaleSlider = ui->scaleSlider;
    m_loadTexBtn  = ui->loadTexBtn;
    m_removeTexBtn = ui->removeTexBtn;
    m_toggleRotBtn = ui->toggleRotBtn;
    m_minBtn       = ui->minBtn;
    m_closeBtn     = ui->closeBtn;
    m_scaleLabel   = ui->scaleLabel;
    m_fpsLabel     = ui->fpsLabel;

    // 设置 OpenGL 上下文格式
    QSurfaceFormat fmt;
    fmt.setVersion(3, 3);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setDepthBufferSize(24);
    fmt.setSamples(4);
    m_glWidget->setFormat(fmt);

    setMinimumSize(640, 420);

    // ---- 3. 暗黑主题 ----
    setupStyleSheets();

    // ---- 4. 标题栏事件（拖拽移动） ----
    setupTitleBar();

    // ---- 5. Windows 暗黑原生标题栏（备用区域） ----
#ifdef _WIN32
    HWND hwnd = (HWND)this->winId();
    BOOL darkMode = TRUE;
    // DWMWA_USE_IMMERSIVE_DARK_MODE = 20 (Windows 10 2004+)
    DwmSetWindowAttribute(hwnd, 20, &darkMode, sizeof(darkMode));
#endif

    // ==================== 信号连接 ====================

    // 加载纹理 → 文件对话框
    connect(m_loadTexBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getOpenFileName(
            this, "选择纹理图片", "",
            "图片文件 (*.jpg *.jpeg *.png *.bmp *.tga *.gif);;所有文件 (*)");
        if (!path.isEmpty())
            m_glWidget->loadTexture(path.toStdString());
    });

    // 移除纹理 → 恢复棋盘格
    connect(m_removeTexBtn, &QPushButton::clicked, this, [this]() {
        m_glWidget->removeTexture();
    });

    // 暂停/继续旋转
    connect(m_toggleRotBtn, &QPushButton::toggled, this, [this](bool checked) {
        m_glWidget->setRotationEnabled(!checked);
        m_toggleRotBtn->setText(checked ? "▶ 恢复旋转" : "⏸ 暂停旋转");
    });

    // 缩放滑块
    connect(m_scaleSlider, &QSlider::valueChanged,
            this, &MainWindow::updateScaleLabel);

    // FPS 更新 → 标题栏
    connect(m_glWidget, &GLWidget::fpsUpdated,
            this, &MainWindow::updateFpsTitle);

    // 滚轮缩放 → 同步滑块
    connect(m_glWidget, &GLWidget::scaleChanged, this, [this](float scale) {
        m_scaleSlider->blockSignals(true);
        m_scaleSlider->setValue(qRound(scale * 100.0f));
        m_scaleSlider->blockSignals(false);
        updateScaleLabel(m_scaleSlider->value());
    });

    // 窗口控制
    connect(m_minBtn,   &QPushButton::clicked, this, &QWidget::showMinimized);
    connect(m_closeBtn, &QPushButton::clicked, this, &QWidget::close);
}

// ============================================================
// 暗黑主题 QSS
// ============================================================
void MainWindow::setupStyleSheets() {
    setStyleSheet(R"(
        QMainWindow, QWidget#centralWidget { background: #1a1a2e; }
        QWidget#contentArea { background: transparent; }
        QWidget#controlPanel { background: transparent; }

        /* 标题栏渐变 */
        QWidget#titleBar {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #16213e, stop:1 #1a1a2e);
            border-bottom: 1px solid #2a2a4a;
        }

        /* 分组框 */
        QGroupBox {
            background: #1e1e3a;
            border: 1px solid #2d2d5a;
            border-radius: 8px;
            margin-top: 8px; padding-top: 16px;
            font-size: 12px; color: #8888cc; font-weight: 600;
        }
        QGroupBox::title {
            subcontrol-origin: margin; left: 10px; padding: 0 6px;
            color: #aaaadd;
        }

        /* 按钮 */
        QPushButton {
            background: #2a2a50; color: #ddd;
            border: 1px solid #3a3a6a; border-radius: 6px;
            padding: 6px 12px; font-size: 12px; font-weight: 600;
        }
        QPushButton:hover {
            background: #3a3a6a; border-color: #5a5a9a; color: #fff;
        }
        QPushButton:pressed { background: #1a1a3a; }

        /* 暂停按钮 - 按下时绿色 */
        QPushButton#toggleRotBtn:checked {
            background: #1b5e20; border-color: #2e7d32; color: #a5d6a7;
        }
        QPushButton#toggleRotBtn:checked:hover { background: #2e7d32; }

        /* 滑块 */
        QSlider::groove:horizontal {
            height: 6px; background: #2a2a50; border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:1,
                stop:0 #4fc3f7, stop:1 #29b6f6);
            border: none; width: 16px; height: 16px;
            margin: -5px 0; border-radius: 8px;
        }
        QSlider::handle:horizontal:hover {
            background: #4dd0e1; width: 18px; height: 18px; margin: -6px 0;
        }
        QSlider::sub-page:horizontal {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0,
                stop:0 #4fc3f7, stop:1 #29b6f6);
            border-radius: 3px;
        }

        QToolTip {
            background: #1a1a2e; color: #e0e0e0;
            border: 1px solid #3a3a6a; border-radius: 4px;
            padding: 4px 8px; font-size: 12px;
        }
    )");
}

// ============================================================
// 标题栏拖拽（通过事件过滤器）
// ============================================================
void MainWindow::setupTitleBar() {
    auto* bar = findChild<QWidget*>("titleBar");
    if (bar) bar->installEventFilter(this);
}

bool MainWindow::eventFilter(QObject* obj, QEvent* event) {
    if (obj->objectName() == "titleBar") {
        switch (event->type()) {
        case QEvent::MouseButtonPress: {
            auto* me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::LeftButton) {
                m_dragging = true;
                m_dragStart = me->globalPos();
                return true;
            }
            break;
        }
        case QEvent::MouseMove: {
            if (m_dragging) {
                auto* me = static_cast<QMouseEvent*>(event);
                move(pos() + me->globalPos() - m_dragStart);
                m_dragStart = me->globalPos();
                return true;
            }
            break;
        }
        case QEvent::MouseButtonRelease: {
            if (static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton)
                m_dragging = false;
            return true;
        }
        case QEvent::MouseButtonDblClick: {
            if (isMaximized()) showNormal(); else showMaximized();
            return true;
        }
        default: break;
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

// ============================================================
// 更新 FPS 显示
// ============================================================
void MainWindow::updateFpsTitle(int fps) {
    if (m_fpsLabel)
        m_fpsLabel->setText(QString("FPS: %1").arg(fps));
    setWindowTitle(QString("glTest · [%1 FPS]").arg(fps));
}

// ============================================================
// 更新缩放百分比
// ============================================================
void MainWindow::updateScaleLabel(int val) {
    if (m_scaleLabel)
        m_scaleLabel->setText(QString("缩放: %1%").arg(val));
    m_glWidget->setScale(val / 100.0f);
}
