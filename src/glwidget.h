#pragma once

#include <QOpenGLWidget>
#include <QTimer>
#include <memory>
#include <vector>

class Shader;
class Texture;
class RenderStrategy;

// ============================================================
// OpenGL 渲染窗口 - QOpenGLWidget 子类
//
// 职责:
//   1. 初始化 OpenGL 环境 (initializeGL)
//   2. 每帧更新 MVP 矩阵并渲染 (paintGL)
//   3. 定时器驱动渲染循环 (60fps)
//   4. 实时 FPS 计算并通过信号传递给 MainWindow
//   5. 接收纹理加载和缩放控制
//
// MVP (Model-View-Projection) 矩阵变换流程:
//   模型矩阵(Model)   = 旋转 × 平移 × 缩放
//   视图矩阵(View)    = 相机位置和朝向
//   投影矩阵(Projection) = 透视/正交投影
//   最终位置 = Projection × View × Model × 顶点位置
// ============================================================

class GLWidget : public QOpenGLWidget {
    Q_OBJECT

public:
    explicit GLWidget(QWidget* parent = nullptr);
    ~GLWidget() override;

    // 从文件加载纹理
    void loadTexture(const std::string& filepath);

    // 移除纹理（恢复默认棋盘格）
    void removeTexture();

    // 启用/禁用自动旋转
    void setRotationEnabled(bool enabled);
    bool rotationEnabled() const { return m_rotationEnabled; }

    // 设置立方体缩放 (0.1 ~ 2.0)
    void setScale(float scale);

    // 设置投影模式: true=正交, false=透视
    void setProjectionMode(bool ortho);
    bool isOrtho() const { return m_orthoMode; }

    // 设置 3D 视口背景色（用于白主题）
    void setClearColor(float r, float g, float b);

signals:
    // 每秒发射一次，更新主窗口标题
    void fpsUpdated(int fps);
    // 缩放值改变时发射 (鼠标滚轮控制)
    void scaleChanged(float scale);

protected:
    // QOpenGLWidget 虚函数
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    // 鼠标事件：拖拽旋转视角
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    // 创建默认棋盘格纹理
    void createDefaultTexture();

    // ---- 核心组件 (使用设计模式) ----
    std::unique_ptr<Shader>          m_shader;          // 着色器程序
    std::unique_ptr<Texture>         m_texture;         // 当前纹理
    std::unique_ptr<RenderStrategy>  m_renderStrategy;  // 渲染策略

    // ---- 变换参数 ----
    float m_rotation        = 0.0f;   // 旋转角度 (度)
    float m_scale           = 1.0f;   // 缩放系数
    float m_rotateX         = 0.0f;   // 鼠标拖拽累积旋转 X
    float m_rotateY         = 0.0f;   // 鼠标拖拽累积旋转 Y
    bool  m_rotationEnabled = true;   // 自动旋转开关
    bool  m_orthoMode       = false;  // 投影模式: false=透视, true=正交

    // ---- 鼠标交互 ----
    QPoint m_lastMousePos;            // 鼠标拖拽的上一次位置

    // ---- 渲染循环 ----
    QTimer* m_renderTimer;            // 驱动渲染的定时器 (≈60fps)
    QTimer* m_fpsTimer;               // FPS 统计定时器 (每秒)
    int     m_frameCount = 0;         // 当前秒的帧计数
};
