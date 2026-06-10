#pragma once

// ============================================================
// 渲染策略基类 (Strategy Pattern)
//
// 定义渲染算法的统一接口，不同的渲染策略可实现不同的效果：
//   - CubeRenderStrategy:  绘制带纹理的旋转立方体
//   - (可扩展) SphereRenderStrategy: 绘制球体
//   - (可扩展) TriangleRenderStrategy: 绘制三角形
//
// 策略模式让渲染算法可以独立于客户端而变化和扩展
// ============================================================

class QOpenGLFunctions_3_3_Core;
class Shader;

class RenderStrategy {
public:
    virtual ~RenderStrategy() = default;

    // 初始化 GPU 资源 (VAO/VBO/EBO)，需在 OpenGL context 下调用
    virtual void init(QOpenGLFunctions_3_3_Core* gl) = 0;

    // 每帧调用：执行绘制命令
    virtual void render(QOpenGLFunctions_3_3_Core* gl, Shader& shader) = 0;

    // 设置要绑定的纹理 ID
    virtual void setTexture(unsigned int texId) = 0;
};
