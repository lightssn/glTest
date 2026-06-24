#include "mainwindow.h"
#include "glwidget.h"
#include "ui_mainwindow.h"  // 由 AUTOUIC 从 mainwindow.ui 生成

#include <QFileDialog>
#include <QMouseEvent>
#include <QApplication>
#include <QFile>
#include <QFileSystemWatcher>
#include <QDir>
#include <QTimer>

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
    m_qssWatcher = new QFileSystemWatcher(this);
    loadStyleSheet();

    // 监听 QSS 文件变化 → 自动热刷新
    connect(m_qssWatcher, &QFileSystemWatcher::fileChanged,
            this, &MainWindow::onStyleSheetChanged);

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

    // 热刷新演示按钮
    m_demoThemeBtn = ui->demoThemeBtn;
    if (m_demoThemeBtn) {
        connect(m_demoThemeBtn, &QPushButton::clicked,
                this, &MainWindow::cycleDemoTheme);
    }
}

// ============================================================
// 外置 QSS 文件加载 + 热刷新
// ============================================================

// 定位 style.qss 文件路径
static QString findStyleSheet() {
    // 1. 优先查找可执行文件同级目录
    QString exeDir = QApplication::applicationDirPath();
    QString path = exeDir + "/style.qss";
    if (QFile::exists(path)) return path;

    // 2. 开发模式下尝试源码目录（在 build 目录运行时）
    QDir d(exeDir);
    while (d.cdUp()) {
        QString src = d.absolutePath() + "/src/style.qss";
        if (QFile::exists(src)) return QFileInfo(src).absoluteFilePath();
    }

    return "";
}

void MainWindow::loadStyleSheet() {
    m_qssPath = findStyleSheet();
    if (m_qssPath.isEmpty()) {
        printf("[QSS] 未找到 style.qss，使用内置默认样式\n");
        return;
    }

    QFile f(m_qssPath);
    if (!f.open(QFile::ReadOnly | QFile::Text)) {
        printf("[QSS] 打开失败: %s\n", qPrintable(m_qssPath));
        return;
    }

    m_originalQss = f.readAll();
    setStyleSheet(m_originalQss);
    printf("[QSS] 已加载: %s (%d bytes)\n",
           qPrintable(m_qssPath), m_originalQss.size());

    // 注册到文件监听器
    if (!m_qssWatcher->files().contains(m_qssPath))
        m_qssWatcher->addPath(m_qssPath);
}

// QSS 文件变更 → 自动重新加载
void MainWindow::onStyleSheetChanged() {
    // Qt 某些编辑器保存时会先删除再创建文件，需要重新注册路径
    if (!QFile::exists(m_qssPath)) {
        printf("[QSS] 文件被移动/删除，尝试恢复监听...\n");
        return;
    }

    // 重新注册（部分编辑器 save 方式会移除 watcher）
    if (!m_qssWatcher->files().contains(m_qssPath))
        m_qssWatcher->addPath(m_qssPath);

    QFile f(m_qssPath);
    if (!f.open(QFile::ReadOnly | QFile::Text)) return;

    QString qss = f.readAll();
    setStyleSheet(qss);

    // 在标题栏闪现刷新提示
    auto old = windowTitle();
    setWindowTitle("✨ QSS 已刷新");
    QTimer::singleShot(1500, this, [this, old]() {
        setWindowTitle(old);
    });

    printf("[QSS] 热刷新完成 (%d bytes)\n", qss.size());
}

// ============================================================
// 应用主题: 0=原始暗黑, 1=纯白底黑字
// ============================================================
void MainWindow::applyTheme(int theme) {
    if (m_originalQss.isEmpty()) return;

    QString qss;
    const char* label;

    switch (theme) {
    case 1: {
        // ========== 纯白底黑字 ==========
        // 颜色替换必须用占位符，因为 "暗→亮" 和 "亮→暗" 两轮
        // 会互相覆盖（如 #0d0d0d→#ffffff 后被 #ffffff→#000000 冲掉）

        qss = m_originalQss;

        // 第0步：特殊长字符串先替换（含颜色值，需在颜色替换之前处理）
        qss.replace("rgba(79, 195, 247, 0.1)", "rgba(0,0,0,0.04)");
        qss.replace("border-bottom: 1px solid #222222",
                    "border-bottom: 1px solid #dddddd");
        qss.replace("QWidget#controlPanel { background: transparent; }",
                    "QWidget#controlPanel { background: #ffffff; }");

        // 第1步：将所有深色原色 → 唯一占位符
        qss.replace("#0d0d0d", "@W00@");
        qss.replace("#111111", "@W01@");
        qss.replace("#141414", "@W02@");
        qss.replace("#1a1a1a", "@W03@");
        qss.replace("#181818", "@W04@");
        qss.replace("#222222", "@W05@");
        qss.replace("#2a2a2a", "@W06@");
        qss.replace("#333333", "@W07@");
        qss.replace("#444444", "@W08@");
        qss.replace("#555555", "@W09@");
        qss.replace("#666666", "@W10@");
        qss.replace("#35355a", "@W11@");

        // 第2步：所有浅色原色 → 深色目标
        // （这时不会误伤第1步产生的占位符）
        qss.replace("#ffffff", "#000000");
        qss.replace("#dddddd", "#111111");
        qss.replace("#e0e0e0", "#111111");
        qss.replace("#cccccc", "#222222");
        qss.replace("#888888", "#555555");
        qss.replace("#aaaaaa", "#333333");
        qss.replace("#aaa",    "#555555");
        qss.replace("#ccc",    "#222222");
        qss.replace("#4fc3f7", "#000000");
        qss.replace("#e53935", "#999999");

        // 第3步：占位符 → 浅色目标
        qss.replace("@W00@", "#ffffff");    // centralWidget → 纯白
        qss.replace("@W01@", "#f0f0f0");    // titleBar → 浅灰
        qss.replace("@W02@", "#f8f8f8");    // QGroupBox → 近白
        qss.replace("@W03@", "#f0f0f0");    // QToolTip
        qss.replace("@W04@", "#ffffff");    // btn:pressed
        qss.replace("@W05@", "#e0e0e0");    // btn bg, slider groove
        qss.replace("@W06@", "#d0d0d0");    // border
        qss.replace("@W07@", "#bbbbbb");    // border:hover
        qss.replace("@W08@", "#aaaaaa");    // border:checked
        qss.replace("@W09@", "#cccccc");    // slider sub-page
        qss.replace("@W10@", "#aaaaaa");    // slider handle
        qss.replace("@W11@", "#cccccc");    // minBtn hover → 浅灰

        // 3D 背景浅灰
        m_glWidget->setClearColor(0.85f, 0.85f, 0.85f);
        label = "⬜";
        break;
    }
    default: {
        // ========== 原始暗黑 ==========
        qss = m_originalQss;
        m_glWidget->setClearColor(0.12f, 0.12f, 0.15f);
        label = "🎨";
        break;
    }
    }

    setStyleSheet(qss);
    m_demoThemeBtn->setText(label);

    // 同步写入 QSS 文件（热刷新持久化）
    if (!m_qssPath.isEmpty()) {
        QFile f(m_qssPath);
        if (f.open(QFile::WriteOnly | QFile::Text)) {
            f.write(qss.toUtf8());
            f.close();
        }
    }
}

// ============================================================
// 按钮点击 → 在 暗黑 ↔ 纯白 之间切换
// ============================================================
void MainWindow::cycleDemoTheme() {
    static int state = 0;
    state = 1 - state;  // 0↔1 来回切换
    applyTheme(state);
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

// Windows 窗口边缘调整大小 (6px 宽的可拖拽边框)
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
