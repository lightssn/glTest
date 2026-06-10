#pragma once

#include "renderstrategy.h"
#include <QOpenGLFunctions_3_3_Core>

// ============================================================
// 立方体渲染策略 - 绘制一个带纹理的 3D 立方体
//
// 数据:
//   24 个顶点（每个面 4 个独立顶点，因法线不同）
//   36 个索引（每个面 2 个三角形，每个三角形 3 个顶点）
//
// 顶点格式: position(3) + texcoord(2) + normal(3) = 8 floats
// ============================================================

class CubeRenderStrategy : public RenderStrategy {
public:
    void init(QOpenGLFunctions_3_3_Core* gl) override;
    void render(QOpenGLFunctions_3_3_Core* gl, Shader& shader) override;
    void setTexture(unsigned int texId) override;

private:
    QOpenGLFunctions_3_3_Core* m_gl = nullptr;
    unsigned int m_vao = 0;   // 顶点数组对象 (Vertex Array Object)
    unsigned int m_vbo = 0;   // 顶点缓冲对象 (Vertex Buffer Object)
    unsigned int m_ebo = 0;   // 索引缓冲对象 (Element Buffer Object)
    unsigned int m_textureId = 0;
    int m_indexCount = 0;
};
