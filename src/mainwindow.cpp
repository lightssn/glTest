#include "mainwindow.h"
#include "glwidget.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSlider>
#include <QPushButton>
#include <QLabel>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>

// ============================================================
// MainWindow 实现
//
// 布局结构: 水平分割
//   左侧: GLWidget (OpenGL 渲染)
//   右侧: 控制面板 (纹理加载、缩放控制)
// ============================================================

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    // ---- 中央部件 ----
    auto* central = new QWidget(this);
    auto* mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(6, 6, 6, 6);
    mainLayout->setSpacing(8);

    // ==================== 左侧: OpenGL 渲染窗口 ====================
    m_glWidget = new GLWidget(this);
    m_glWidget->setMinimumSize(480, 360);
    // 设置 OpenGL 上下文格式 (3.3 Core Profile)
    QSurfaceFormat fmt;
    fmt.setVersion(3, 3);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setDepthBufferSize(24);
    fmt.setSamples(4);
    m_glWidget->setFormat(fmt);

    // ==================== 右侧: 控制面板 ====================
    auto* rightPanel = new QWidget(this);
    rightPanel->setFixedWidth(200);
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setSpacing(16);
    rightLayout->setContentsMargins(4, 8, 4, 8);

    // ---- 纹理控制组 (Factory Pattern 的客户端) ----
    auto* texGroup = new QGroupBox("纹理控制", this);
    auto* texLayout = new QVBoxLayout(texGroup);
    texLayout->setSpacing(6);

    auto* texDesc = new QLabel("为立方体加载本地纹理\n支持 JPG/PNG/BMP/TGA/GIF", this);
    texDesc->setWordWrap(true);
    texDesc->setStyleSheet("color: #888; font-size: 12px;");
    texLayout->addWidget(texDesc);

    m_loadTexBtn = new QPushButton("📁 加载纹理...", this);
    m_loadTexBtn->setMinimumHeight(36);
    texLayout->addWidget(m_loadTexBtn);

    rightLayout->addWidget(texGroup);

    // ---- 缩放控制组 ----
    auto* scaleGroup = new QGroupBox("缩放控制", this);
    auto* scaleLayout = new QVBoxLayout(scaleGroup);
    scaleLayout->setSpacing(6);

    m_scaleLabel = new QLabel("缩放: 100%", this);
    m_scaleLabel->setStyleSheet("font-weight: bold;");
    scaleLayout->addWidget(m_scaleLabel);

    m_scaleSlider = new QSlider(Qt::Horizontal, this);
    m_scaleSlider->setRange(10, 200);        // 10% ~ 200%
    m_scaleSlider->setValue(100);             // 默认 100%
    m_scaleSlider->setTickPosition(QSlider::TicksBelow);
    m_scaleSlider->setTickInterval(20);
    scaleLayout->addWidget(m_scaleSlider);

    rightLayout->addWidget(scaleGroup);
    rightLayout->addStretch();  // 填充剩余空间

    // ==================== 组装布局 ====================
    mainLayout->addWidget(m_glWidget, 1);   // 左侧占比 1 (拉伸)
    mainLayout->addWidget(rightPanel);       // 右侧固定宽度
    central->setLayout(mainLayout);
    setCentralWidget(central);

    // 初始窗口大小
    resize(960, 640);
    setWindowTitle("等待渲染...");
    setMinimumSize(640, 400);

    // ==================== 信号连接 ====================

    // 加载纹理按钮 → 打开文件对话框
    connect(m_loadTexBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getOpenFileName(
            this, "选择纹理图片", "",
            "图片文件 (*.jpg *.jpeg *.png *.bmp *.tga *.gif);;所有文件 (*)");
        if (!path.isEmpty()) {
            m_glWidget->loadTexture(path.toStdString());
        }
    });

    // 缩放滑块 → 更新 Label 和 GLWidget 缩放
    connect(m_scaleSlider, &QSlider::valueChanged, this, [this](int val) {
        m_scaleLabel->setText(QString("缩放: %1%").arg(val));
        m_glWidget->setScale(val / 100.0f);
    });

    // GLWidget FPS 更新 → 更新窗口标题
    connect(m_glWidget, &GLWidget::fpsUpdated,
            this, &MainWindow::updateFpsTitle);

    // GLWidget 滚轮缩放 → 同步滑块位置 (阻断信号避免循环)
    connect(m_glWidget, &GLWidget::scaleChanged, this, [this](float scale) {
        m_scaleSlider->blockSignals(true);
        m_scaleSlider->setValue(qRound(scale * 100.0f));
        m_scaleSlider->blockSignals(false);
        m_scaleLabel->setText(QString("缩放: %1%").arg(qRound(scale * 100.0f)));
    });
}

// ============================================================
// 更新窗口标题为实时帧数
// ============================================================
void MainWindow::updateFpsTitle(int fps) {
    setWindowTitle(QString("当前FPS: %1  |  glTest - OpenGL 3.3 学习工具")
                   .arg(fps));
}
