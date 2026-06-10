#pragma once

#include <string>
#include <cstdio>
#include "glfunctions.h"

// ============================================================
// 着色器类 - 封装 GLSL 程序的编译、链接和使用
// 嵌入默认着色器源码，无需外部文件即可运行
//
// 学习重点:
//   1. glCreateShader / glShaderSource / glCompileShader
//   2. glCreateProgram / glAttachShader / glLinkProgram
//   3. Uniform 变量的设置
// ============================================================

// ---------- 默认顶点着色器 (Vertex Shader) ----------
// 负责 MVP 矩阵变换：将顶点从模型空间 → 世界空间 → 观察空间 → 裁剪空间
static const char* DEFAULT_VERT_SRC = R"(
#version 330 core
// ----- 顶点着色器 -----
// 输入: 位置(location=0)、纹理坐标(1)、法线(2)
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTexCoord;
layout(location = 2) in vec3 aNormal;

// 输出到片段着色器
out vec2 vTexCoord;
out vec3 vFragPos;    // 片段在世界空间的位置（用于光照）
out vec3 vNormal;     // 片段在世界空间的法线

// MVP 矩阵
uniform mat4 uModel;       // 模型矩阵: 局部 → 世界
uniform mat4 uView;        // 观察矩阵: 世界 → 观察
uniform mat4 uProjection;  // 投影矩阵: 观察 → 裁剪

void main() {
    // 1. 模型变换: 将顶点从模型空间变换到世界空间
    // 2. 视图变换: 从世界空间变换到观察空间（相机视角）
    // 3. 投影变换: 从观察空间变换到裁剪空间（透视/正交）
    gl_Position = uProjection * uView * uModel * vec4(aPos, 1.0);

    // 传递纹理坐标
    vTexCoord = aTexCoord;

    // 计算世界空间中的位置和法线（用于片段着色器的光照）
    vFragPos   = vec3(uModel * vec4(aPos, 1.0));
    // 法线矩阵 = 模型矩阵的逆转置的左上3x3
    // (避免非统一缩放导致法线方向错误)
    vNormal    = mat3(transpose(inverse(uModel))) * aNormal;
}
)";

// ---------- 默认片段着色器 (Fragment Shader) ----------
// 负责像素最终颜色计算：纹理采样 × 光照
static const char* DEFAULT_FRAG_SRC = R"(
#version 330 core
// ----- 片段着色器 -----
in vec2 vTexCoord;
in vec3 vFragPos;
in vec3 vNormal;

out vec4 FragColor;

uniform sampler2D uTexture;   // 纹理采样器
uniform vec3 uLightDir;        // 光源方向（世界空间）

void main() {
    // 1. 纹理采样: 获取该像素对应的纹理颜色
    vec4 texColor = texture(uTexture, vTexCoord);
    if (texColor.a < 0.1) discard;  // 透明像素丢弃

    // 2. 简单光照计算 (Lambertian 漫反射)
    vec3 lightDir = normalize(uLightDir);
    vec3 normal   = normalize(vNormal);
    float diff    = max(dot(normal, lightDir), 0.0);

    // 3. 环境光 (模拟间接光照) + 漫反射 (直接光照)
    vec3 ambient  = 0.25 * texColor.rgb;
    vec3 diffuse  = 0.75 * diff * texColor.rgb;

    FragColor = vec4(ambient + diffuse, 1.0);
}
)";

// ---------- Shader 类 ----------

class Shader {
public:
    Shader() = default;
    ~Shader() { cleanup(); }

    // 禁止拷贝，允许移动
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept : m_program(other.m_program) { other.m_program = 0; }
    Shader& operator=(Shader&& other) noexcept {
        if (this != &other) {
            cleanup();
            m_program = other.m_program;
            other.m_program = 0;
        }
        return *this;
    }

    // 从源码字符串加载并编译着色器程序
    // 使用默认着色器（初学者可直接查看上面的 DEFAULT_VERT_SRC 和 DEFAULT_FRAG_SRC）
    bool loadFromSource(const char* vertSrc = DEFAULT_VERT_SRC,
                        const char* fragSrc = DEFAULT_FRAG_SRC) {
        cleanup();

        GLuint vert = compileShader(GL_VERTEX_SHADER, vertSrc);
        if (!vert) return false;

        GLuint frag = compileShader(GL_FRAGMENT_SHADER, fragSrc);
        if (!frag) { GLFunctions::instance().glDeleteShader(vert); return false; }

        // 链接着色器程序
        m_program = GLFunctions::instance().glCreateProgram();
        GLFunctions::instance().glAttachShader(m_program, vert);
        GLFunctions::instance().glAttachShader(m_program, frag);
        GLFunctions::instance().glLinkProgram(m_program);

        // 检查链接是否成功
        GLint success = 0;
        GLFunctions::instance().glGetProgramiv(m_program, GL_LINK_STATUS, &success);
        if (!success) {
            char log[512];
            GLFunctions::instance().glGetProgramInfoLog(m_program, sizeof(log), nullptr, log);
            printf("[Shader] 程序链接失败: %s\n", log);
            cleanup();
            GLFunctions::instance().glDeleteShader(vert);
            GLFunctions::instance().glDeleteShader(frag);
            return false;
        }

        // 链接完成后可删除着色器对象
        GLFunctions::instance().glDeleteShader(vert);
        GLFunctions::instance().glDeleteShader(frag);
        return true;
    }

    // 激活着色器程序
    void bind()   const { GLFunctions::instance().glUseProgram(m_program); }
    void unbind() const { GLFunctions::instance().glUseProgram(0); }

    // ---- Uniform 设置工具函数 ----
    void setMat4(const char* name, const float* mat) const {
        GLFunctions::instance().glUniformMatrix4fv(GLFunctions::instance().glGetUniformLocation(m_program, name), 1, GL_FALSE, mat);
    }
    void setVec3(const char* name, float x, float y, float z) const {
        GLFunctions::instance().glUniform3f(GLFunctions::instance().glGetUniformLocation(m_program, name), x, y, z);
    }
    void setFloat(const char* name, float val) const {
        GLFunctions::instance().glUniform1f(GLFunctions::instance().glGetUniformLocation(m_program, name), val);
    }
    void setInt(const char* name, int val) const {
        GLFunctions::instance().glUniform1i(GLFunctions::instance().glGetUniformLocation(m_program, name), val);
    }

    GLuint program() const { return m_program; }
    bool   isValid() const { return m_program != 0; }

private:
    // 编译单个着色器
    static GLuint compileShader(GLenum type, const char* source) {
        GLuint shader = GLFunctions::instance().glCreateShader(type);
        GLFunctions::instance().glShaderSource(shader, 1, &source, nullptr);
        GLFunctions::instance().glCompileShader(shader);

        GLint success = 0;
        GLFunctions::instance().glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            char log[512];
            GLFunctions::instance().glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            const char* typeStr = (type == GL_VERTEX_SHADER) ? "顶点" : "片段";
            printf("[Shader] %s着色器编译失败: %s\n", typeStr, log);
            GLFunctions::instance().glDeleteShader(shader);
            return 0;
        }
        return shader;
    }

    void cleanup() {
        if (m_program) { GLFunctions::instance().glDeleteProgram(m_program); m_program = 0; }
    }

    GLuint m_program = 0;
};
