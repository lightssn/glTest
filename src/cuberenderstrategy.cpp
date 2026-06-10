#include "cuberenderstrategy.h"
#include "shader.h"
#include <cstdio>

// ============================================================
// 立方体顶点数据
// 每个顶点: position(3) + texcoord(2) + normal(3) = 8 floats
// ============================================================
static const float CUBE_VERTICES[] = {
    // ---- 位置 (xyz) ----  纹理坐标 (uv)  法线 (xyz) ----
    // 前面 (Front, +Z)
    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,  0.0f,  0.0f,  1.0f,
     0.5f, -0.5f,  0.5f,  1.0f, 0.0f,  0.0f,  0.0f,  1.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 1.0f,  0.0f,  0.0f,  1.0f,
    -0.5f,  0.5f,  0.5f,  0.0f, 1.0f,  0.0f,  0.0f,  1.0f,
    // 后面 (Back, -Z)
     0.5f, -0.5f, -0.5f,  0.0f, 0.0f,  0.0f,  0.0f, -1.0f,
    -0.5f, -0.5f, -0.5f,  1.0f, 0.0f,  0.0f,  0.0f, -1.0f,
    -0.5f,  0.5f, -0.5f,  1.0f, 1.0f,  0.0f,  0.0f, -1.0f,
     0.5f,  0.5f, -0.5f,  0.0f, 1.0f,  0.0f,  0.0f, -1.0f,
    // 上面 (Top, +Y)
    -0.5f,  0.5f, -0.5f,  0.0f, 0.0f,  0.0f,  1.0f,  0.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 0.0f,  0.0f,  1.0f,  0.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 1.0f,  0.0f,  1.0f,  0.0f,
    -0.5f,  0.5f,  0.5f,  0.0f, 1.0f,  0.0f,  1.0f,  0.0f,
    // 下面 (Bottom, -Y)
    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,  0.0f, -1.0f,  0.0f,
     0.5f, -0.5f,  0.5f,  1.0f, 0.0f,  0.0f, -1.0f,  0.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 1.0f,  0.0f, -1.0f,  0.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,  0.0f, -1.0f,  0.0f,
    // 右面 (Right, +X)
     0.5f, -0.5f, -0.5f,  0.0f, 0.0f,  1.0f,  0.0f,  0.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 0.0f,  1.0f,  0.0f,  0.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 1.0f,  1.0f,  0.0f,  0.0f,
     0.5f, -0.5f,  0.5f,  0.0f, 1.0f,  1.0f,  0.0f,  0.0f,
    // 左面 (Left, -X)
    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f, -1.0f,  0.0f,  0.0f,
    -0.5f,  0.5f,  0.5f,  1.0f, 0.0f, -1.0f,  0.0f,  0.0f,
    -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, -1.0f,  0.0f,  0.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, -1.0f,  0.0f,  0.0f,
};

// 索引数据 (36 个索引 = 6 个面 × 2 三角形 × 3 顶点)
static const unsigned int CUBE_INDICES[] = {
     0,  1,  2,   0,  2,  3,   // 前面
     4,  5,  6,   4,  6,  7,   // 后面
     8, 11, 10,   8, 10,  9,   // 上面 (CCW from +Y, 法线向外)
    12, 15, 14,  12, 14, 13,   // 下面 (CCW from -Y, 法线向外)
    16, 17, 18,  16, 18, 19,   // 右面
    20, 21, 22,  20, 22, 23,   // 左面
};

// stride: 每个顶点的字节数 (8 floats × 4 bytes)
static const int STRIDE = 8 * 4;
static const int POS_OFFSET  = 0;           // 位置偏移: 0
static const int TEX_OFFSET  = 3 * 4;       // 纹理坐标偏移: 12 bytes
static const int NORMAL_OFFSET = 5 * 4;     // 法线偏移: 20 bytes

void CubeRenderStrategy::init(QOpenGLFunctions_3_3_Core* gl) {
    m_gl = gl;
    m_indexCount = 36;

    // ---- 创建 VAO (Vertex Array Object) ----
    // VAO 记录了所有顶点属性指针的配置，切换 VAO 即可切换完整的顶点配置
    m_gl->glGenVertexArrays(1, &m_vao);
    m_gl->glGenBuffers(1, &m_vbo);
    m_gl->glGenBuffers(1, &m_ebo);

    m_gl->glBindVertexArray(m_vao);

    // ---- VBO: 上传顶点数据到 GPU ----
    m_gl->glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    m_gl->glBufferData(GL_ARRAY_BUFFER, sizeof(CUBE_VERTICES), CUBE_VERTICES, GL_STATIC_DRAW);

    // ---- EBO: 上传索引数据 ----
    m_gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    m_gl->glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(CUBE_INDICES), CUBE_INDICES, GL_STATIC_DRAW);

    // ---- 设置顶点属性指针 ----
    // 位置属性 (location = 0): 3 floats, 起始偏移 0
    m_gl->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, STRIDE, nullptr);
    m_gl->glEnableVertexAttribArray(0);

    // 纹理坐标属性 (location = 1): 2 floats, 起始偏移 12 bytes
    m_gl->glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, STRIDE, (void*)(intptr_t)(TEX_OFFSET));
    m_gl->glEnableVertexAttribArray(1);

    // 法线属性 (location = 2): 3 floats, 起始偏移 20 bytes
    m_gl->glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, STRIDE, (void*)(intptr_t)(NORMAL_OFFSET));
    m_gl->glEnableVertexAttribArray(2);

    // 解绑 VAO (好习惯: 避免后续误操作)
    m_gl->glBindVertexArray(0);

    printf("[CubeRenderStrategy] 初始化完成 (%d 顶点, %d 索引)\n",
           24, m_indexCount);
}

void CubeRenderStrategy::render(QOpenGLFunctions_3_3_Core* gl, Shader& shader) {
    if (!m_vao) return;

    shader.bind();

    // 绑定纹理到纹理单元 0
    m_gl->glActiveTexture(GL_TEXTURE0);
    m_gl->glBindTexture(GL_TEXTURE_2D, m_textureId);
    shader.setInt("uTexture", 0);  // 采样器绑定到单元 0

    // 设置光源方向（从右上后方照射）
    shader.setVec3("uLightDir", 0.5f, 0.8f, 0.6f);

    // 绘制索引化几何体
    m_gl->glBindVertexArray(m_vao);
    m_gl->glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
    m_gl->glBindVertexArray(0);

    shader.unbind();
}

void CubeRenderStrategy::setTexture(unsigned int texId) {
    m_textureId = texId;
}
