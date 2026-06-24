#include "glwidget.h"
#include "shader.h"
#include "texture.h"
#include "cuberenderstrategy.h"

#include <QMouseEvent>
#include <QMatrix4x4>
#include <QVector3D>
#include <algorithm>  // std::clamp, std::max
#include <cstdio>
#include <cmath>

// ============================================================
// GLWidget 实现
//
// 渲染管线流程:
//   1. initializeGL()  - 初始化OpenGL、编译着色器、创建VBO/VAO
//   2. paintGL()       - 每帧: 更新角度 → 计算MVP → 设置Uniform → 绘制
//   3. resizeGL()      - 窗口大小变化时更新视口和投影矩阵
// ============================================================

GLWidget::GLWidget(QWidget* parent) : QOpenGLWidget(parent) {
    // 设置焦点策略以接收键盘事件
    setFocusPolicy(Qt::StrongFocus);
    // 启用鼠标追踪以支持拖拽
    setMouseTracking(true);

    // ---- 渲染定时器: 每 16ms 触发一次 (~60 FPS) ----
    m_renderTimer = new QTimer(this);
    connect(m_renderTimer, &QTimer::timeout, this, [this]() {
        update();  // 触发 paintGL() 重绘
        });
    m_renderTimer->start(16);

    // ---- FPS 统计定时器: 每秒计算一次帧数 ----
    m_fpsTimer = new QTimer(this);
    connect(m_fpsTimer, &QTimer::timeout, this, [this]() {
        emit fpsUpdated(m_frameCount);
        m_frameCount = 0;
        });
    m_fpsTimer->start(1000);
    }

GLWidget::~GLWidget() {
    // QOpenGLWidget 析构时会自动清理 OpenGL 资源
    // 但智能指针的析构函数需要 OpenGL context
    // 所以在这里显式释放
    makeCurrent();
    m_renderStrategy.reset();
    m_texture.reset();
    m_shader.reset();
    doneCurrent();
    }

void GLWidget::initializeGL() {
    GLFunctions::instance().init(); //初始化OpenGL函数指针

    //设置OpenGL状态
    GLFunctions::instance().glEnable(GL_DEPTH_TEST);   // 开启深度测试: 正确遮挡关系
    GLFunctions::instance().glEnable(GL_CULL_FACE);    // 开启背面剔除: 提升性能
    GLFunctions::instance().glCullFace(GL_BACK);       // 剔除背面
    GLFunctions::instance().glClearColor(0.12f, 0.12f, 0.15f, 1.0f);  // 深灰色背景

    printf("[GLWidget] OpenGL 初始化完成\n");
    printf("[GLWidget] 渲染器: %s\n", (const char*)GLFunctions::instance().glGetString(GL_RENDERER));
    printf("[GLWidget] 版本:   %s\n", (const char*)GLFunctions::instance().glGetString(GL_VERSION));

    //编译着色器程序
    m_shader = std::make_unique<Shader>();
    if (!m_shader->loadFromSource()) {
        printf("[GLWidget] 错误: 着色器编译失败!\n");
        return;
        }
    printf("[GLWidget] 着色器编译成功\n");

    //创建渲染策略
    m_renderStrategy = std::make_unique<CubeRenderStrategy>();
    m_renderStrategy->init(&GLFunctions::instance());

    //创建默认纹理 (棋盘格)
    createDefaultTexture();
    }//initializeGL

void GLWidget::resizeGL(int w, int h) {
    GLFunctions::instance().glViewport(0, 0, w, h);
    }

void GLWidget::paintGL() {
    ++m_frameCount; //帧计数

    //清空颜色和深度缓冲
    GLFunctions::instance().glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!m_shader || !m_shader->isValid() || !m_renderStrategy) return;

    // 更新旋转角度 (自动旋转 + 鼠标交互)
    if (m_rotationEnabled)
        m_rotation += 1.0f;  // 每帧旋转 1 度

    //模型矩阵
    QMatrix4x4 model;
    model.translate(0.0f, 0.0f, 0.0f);              // 平移到原点
    model.rotate(m_rotateY, 0.0f, 1.0f, 0.0f);      // 鼠标Y轴旋转
    model.rotate(m_rotateX, 1.0f, 0.0f, 0.0f);      // 鼠标X轴旋转
    model.rotate(m_rotation, 0.0f, 1.0f, 0.0f);     // 自动绕Y轴旋转
    model.scale(m_scale);                             // 缩放

    //视图矩阵
    QMatrix4x4 view;
    view.translate(0.0f, 0.0f, -3.5f);

    //投影矩阵
    float aspect = static_cast<float>(width()) / std::max(height(), 1);
    QMatrix4x4 projection;
    if (m_orthoMode) { //正交投影
        float size = 2.0f;
        projection.ortho(-size * aspect, size * aspect, -size, size, 0.1f, 100.0f);
        }
    else {   //透视投影
        projection.perspective(45.0f, aspect, 0.1f, 100.0f);
        }

    //设置uniform
    m_shader->bind();
    m_shader->setMat4("uModel",       model.constData());
    m_shader->setMat4("uView",        view.constData());
    m_shader->setMat4("uProjection",  projection.constData());
    m_shader->unbind();

    //设置渲染策略
    m_renderStrategy->render(&GLFunctions::instance(), *m_shader);
    }//paintGL

// 加载纹理
void GLWidget::loadTexture(const std::string& filepath) {
    makeCurrent();
    auto tex = Texture::fromFile(filepath);
    if (tex) {
        m_texture = std::move(tex);
        m_renderStrategy->setTexture(m_texture->id());
        printf("[GLWidget] 纹理加载成功: %s\n", filepath.c_str());
        }
    else {
        printf("[GLWidget] 纹理加载失败: %s\n", filepath.c_str());
        }
    doneCurrent();
    }

// 设置缩放
void GLWidget::setScale(float scale) {
    m_scale = scale;
    }

// 鼠标交互: 拖拽旋转视角
void GLWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_lastMousePos = event->pos();  // 记录拖拽起始位置
        }
    }

void GLWidget::mouseMoveEvent(QMouseEvent* event) {
    if (event->buttons() & Qt::LeftButton) {
        // 根据鼠标移动增量更新旋转角度
        QPoint delta = event->pos() - m_lastMousePos;
        m_rotateX += delta.y() * 0.3f;  // 上下拖动 → 绕X轴
        m_rotateY += delta.x() * 0.3f;  // 左右拖动 → 绕Y轴
        m_lastMousePos = event->pos();
        }
    }

void GLWidget::wheelEvent(QWheelEvent* event) {
    // 滚轮调节缩放 (angleDelta().y() 返回鼠标滚轮滚动步数, 通常 ±120)
    float delta = event->angleDelta().y() / 120.0f * 0.1f;
    m_scale = std::clamp(m_scale + delta, 0.1f, 3.0f);
    emit scaleChanged(m_scale);  // 通知 MainWindow 更新滑块
    event->accept();
    }

// ============================================================
// 创建默认棋盘格纹理
// ============================================================
void GLWidget::createDefaultTexture() {
    const int TEX_SIZE = 64;
    unsigned char checker[TEX_SIZE * TEX_SIZE * 4];
    for (int y = 0; y < TEX_SIZE; ++y) {
        for (int x = 0; x < TEX_SIZE; ++x) {
            bool white = ((x / 8) + (y / 8)) % 2 == 0;
            int idx = (y * TEX_SIZE + x) * 4;
            if (white) {
                checker[idx+0] = 220;
                checker[idx+1] = 220;
                checker[idx+2] = 220;
                checker[idx+3] = 255;
                }
            else {
                checker[idx+0] = 80;
                checker[idx+1] = 80;
                checker[idx+2] = 90;
                checker[idx+3] = 255;
                }
            }
        }
    auto defaultTex = std::make_unique<Texture>();
    defaultTex->create(checker, TEX_SIZE, TEX_SIZE);
    m_texture = std::move(defaultTex);
    m_renderStrategy->setTexture(m_texture->id());
    }

// ============================================================
// 设置投影模式: true=正交, false=透视
// ============================================================
void GLWidget::setProjectionMode(bool ortho) {
    m_orthoMode = ortho;
    update();
    }

// ============================================================
// 移除纹理 (恢复默认棋盘格)
// ============================================================
void GLWidget::removeTexture() {
    makeCurrent();
    createDefaultTexture();
    printf("[GLWidget] 纹理已移除，恢复默认棋盘格\n");
    doneCurrent();
    }

// ============================================================
// 启用/禁用自动旋转
// ============================================================
void GLWidget::setRotationEnabled(bool enabled) {
    m_rotationEnabled = enabled;
    }

// ============================================================
// 设置 3D 视口背景色（主题切换用）
// ============================================================
void GLWidget::setClearColor(float r, float g, float b) {
    makeCurrent();
    GLFunctions::instance().glClearColor(r, g, b, 1.0f);
    doneCurrent();
    update();  // 立即重绘
    }
