#pragma once

#include <memory>
#include <string>
#include "glfunctions.h"

// ============================================================
// 纹理类 - 封装 OpenGL 纹理对象的创建、绑定和文件加载
//
// 职责:
//   1. GPU 管理: 创建纹理对象、上传像素数据、绑定、释放
//   2. 文件加载: fromFile() 静态方法，支持 jpg/png/bmp/tga/gif
//
// 使用示例:
//   auto tex = Texture::fromFile("image.jpg");  // 从文件加载
//   tex->bind(GL_TEXTURE0);                      // 绑定到管线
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

    // 将 RGBA 像素数据上传到 GPU 并创建 OpenGL 纹理对象
    bool create(const unsigned char* data, int w, int h);

    // ---- 文件加载（静态工厂方法） ----

    // 从图像文件加载纹理（支持 jpg/png/bmp/tga/gif 等格式）
    // 返回 nullptr 表示加载失败
    static std::unique_ptr<Texture> fromFile(const std::string& filepath);

    // ---- 查询 ----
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
};//Texture
