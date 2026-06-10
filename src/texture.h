#pragma once

#include "glfunctions.h"

// ============================================================
// 纹理类 - 封装 OpenGL 纹理对象的创建和绑定
// 职责: 管理 OpenGL 纹理 ID，提供绑定接口
// 纹理的实际数据加载由 TextureFactory 完成
// ============================================================

class Texture {
public:
    Texture() = default;
    ~Texture() { cleanup(); }

    // 禁止拷贝，允许移动
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& other) noexcept
        : m_id(other.m_id), m_width(other.m_width), m_height(other.m_height) {
        other.m_id = 0; other.m_width = 0; other.m_height = 0;
    }
    Texture& operator=(Texture&& other) noexcept {
        if (this != &other) {
            cleanup();
            m_id = other.m_id; m_width = other.m_width; m_height = other.m_height;
            other.m_id = 0; other.m_width = 0; other.m_height = 0;
        }
        return *this;
    }

    // 在 OpenGL 中创建纹理对象并上传像素数据
    // data: RGBA 格式像素数据 (未压缩)
    bool create(const unsigned char* data, int w, int h) {
        cleanup();

        GLFunctions::instance().glGenTextures(1, &m_id);
        GLFunctions::instance().glBindTexture(GL_TEXTURE_2D, m_id);

        // 设置纹理参数
        GLFunctions::instance().glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        GLFunctions::instance().glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        GLFunctions::instance().glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        GLFunctions::instance().glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        // 上传纹理数据到 GPU
        GLFunctions::instance().glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0,
                        GL_RGBA, GL_UNSIGNED_BYTE, data);
        GLFunctions::instance().glGenerateMipmap(GL_TEXTURE_2D);

        m_width  = w;
        m_height = h;
        return true;
    }

    // 绑定纹理到指定纹理单元
    void bind(GLenum unit = GL_TEXTURE0) const {
        GLFunctions::instance().glActiveTexture(unit);
        GLFunctions::instance().glBindTexture(GL_TEXTURE_2D, m_id);
    }

    unsigned int id()     const { return m_id; }
    int          width()  const { return m_width; }
    int          height() const { return m_height; }
    bool         valid()  const { return m_id != 0; }

private:
    void cleanup() {
        if (m_id) { GLFunctions::instance().glDeleteTextures(1, &m_id); m_id = 0; }
    }

    unsigned int m_id     = 0;
    int          m_width  = 0;
    int          m_height = 0;
};
