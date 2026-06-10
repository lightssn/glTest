#include "mainwindow.h"
#include "glwidget.h"
#include "ui_mainwindow.h"  // 由 AUTOUIC 从 mainwindow.ui 生成

#include <QFileDialog>
#include <QMouseEvent>
#include <QApplication>

// Windows 暗黑标题栏 + 窗口边缘调整
#ifdef _WIN32
#include <windows.h>
#include <windowsx.h>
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
    m_viewToggleBtn = ui->viewToggleBtn;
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

    // 确保滑块范围（覆盖 .ui 设置）
    m_scaleSlider->setRange(10, 200);
    m_scaleSlider->setValue(100);

    // ---- 3. 暗黑主题 ----
    setupStyleSheets();

    // ---- 4. 标题栏事件（拖拽移动） ----
    setupTitleBar();

    // ---- 5. Windows 暗黑原生标题栏 ----
#ifdef _WIN32
    HWND hwnd = (HWND)this->winId();
    BOOL darkMode = TRUE;
    DwmSetWindowAttribute(hwnd, 20, &darkMode, sizeof(darkMode));
#endif

    // ==================== 信号连接 ====================

    // 加载纹理
    connect(m_loadTexBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getOpenFileName(
            this, "选择纹理图片", "",
            "图片文件 (*.jpg *.jpeg *.png *.bmp *.tga *.gif);;所有文件 (*)");
        if (!path.isEmpty())
            m_glWidget->loadTexture(path.toStdString());
    });

    // 移除纹理
    connect(m_removeTexBtn, &QPushButton::clicked, this, [this]() {
        m_glWidget->removeTexture();
    });

    // 暂停/继续旋转
    connect(m_toggleRotBtn, &QPushButton::clicked, this, [this]() {
        bool isRotating = m_glWidget->rotationEnabled();
        m_glWidget->setRotationEnabled(!isRotating);
        m_toggleRotBtn->setText(isRotating ? "▶ 恢复旋转" : "⏸ 暂停旋转");
    });

    // 透视/正交切换
    connect(m_viewToggleBtn, &QPushButton::clicked, this, [this]() {
        bool isOrtho = m_glWidget->isOrtho();
        m_glWidget->setProjectionMode(!isOrtho);
        m_viewToggleBtn->setText(isOrtho ? "🔲 正交视图" : "🔳 透视视图");
    });

    // 缩放滑块
    connect(m_scaleSlider, &QSlider::valueChanged,
            this, &MainWindow::updateScaleLabel);

    // FPS 更新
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
        QMainWindow, QWidget#centralWidget { background: #0d0d0d; }
        QWidget#contentArea { background: transparent; }
        QWidget#controlPanel { background: transparent; }

        /* 标题栏 */
        QWidget#titleBar {
            background: #111111;
            border-bottom: 1px solid #222222;
        }
        QLabel#titleLabel {
            font-size: 12pt;
        }
        QLabel#fpsLabel {
            font-size: 12pt;
        }

        /* 分组框 */
        QGroupBox {
            background: #141414;
            border: 1px solid #2a2a2a;
            border-radius: 8px;
            margin-top: 8px; padding-top: 20px;
            color: #888888; font-weight: 600;
        }
        QGroupBox::title {
            subcontrol-origin: margin; left: 12px; padding: 0 6px;
            color: #aaaaaa;
        }

        /* 按钮 - 字体缩小一半 */
        QPushButton {
            background: #222222; color: #dddddd;
            border: 1px solid #333333; border-radius: 6px;
            padding: 8px 16px; font-weight: 600;
            font-size: 9pt;
        }
        QPushButton:hover {
            background: #333333; border-color: #555555; color: #ffffff;
        }
        QPushButton:pressed { background: #181818; }

        /* 暂停按钮状态 */
        QPushButton#toggleRotBtn:checked {
            background: #1a1a1a; border-color: #444444; color: #888888;
        }
        QPushButton#toggleRotBtn:checked:hover { background: #2a2a2a; }

        /* 滑块 */
        QSlider::groove:horizontal {
            height: 6px; background: #222222; border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #666666;
            border: none; width: 18px; height: 18px;
            margin: -6px 0; border-radius: 9px;
        }
        QSlider::handle:horizontal:hover {
            background: #888888; width: 20px; height: 20px; margin: -7px 0;
        }
        QSlider::sub-page:horizontal {
            background: #555555;
            border-radius: 3px;
        }

        /* 标题栏按钮保持小字 */
        QPushButton#minBtn, QPushButton#closeBtn {
            font-size: 14pt; padding: 4px 10px;
        }

        QToolTip {
            background: #1a1a1a; color: #e0e0e0;
            border: 1px solid #333333; border-radius: 4px;
            padding: 4px 8px;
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
            // 双击最大化/还原
            if (isMaximized()) showNormal(); else showMaximized();
            return true;
        }
        default: break;
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

// ============================================================
// Windows 窗口边缘调整大小 (6px 宽的可拖拽边框)
// ============================================================
#ifdef _WIN32
bool MainWindow::nativeEvent(const QByteArray& eventType, void* message,
                             long* result) {
    MSG* msg = static_cast<MSG*>(message);
    if (msg->message == WM_NCHITTEST) {
        const int border = 6;  // 边缘宽度
        RECT wr;
        GetWindowRect(msg->hwnd, &wr);
        int x = GET_X_LPARAM(msg->lParam);
        int y = GET_Y_LPARAM(msg->lParam);

        bool left   = (x - wr.left)   < border;
        bool right  = (wr.right - x)  < border;
        bool top    = (y - wr.top)    < border;
        bool bottom = (wr.bottom - y) < border;

        if (top && left)       *result = HTTOPLEFT;
        else if (top && right) *result = HTTOPRIGHT;
        else if (bottom && left) *result = HTBOTTOMLEFT;
        else if (bottom && right) *result = HTBOTTOMRIGHT;
        else if (left)         *result = HTLEFT;
        else if (right)        *result = HTRIGHT;
        else if (top)          *result = HTTOP;
        else if (bottom)       *result = HTBOTTOM;
        else return false;

        return true;
    }
    return false;
}
#endif

// ============================================================
// 更新标题栏 FPS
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
