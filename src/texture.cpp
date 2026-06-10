#include "texture.h"
#include <cstdio>
#include <vector>
#include <FreeImage.h>

// 将 RGBA 像素数据上传到 GPU
bool Texture::create(const unsigned char* data, int w, int h) {
    cleanup();

    GLFunctions::instance().glGenTextures(1, &m_id);
    GLFunctions::instance().glBindTexture(GL_TEXTURE_2D, m_id);

    GLFunctions::instance().glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    GLFunctions::instance().glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    GLFunctions::instance().glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    GLFunctions::instance().glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    GLFunctions::instance().glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0,
                                         GL_RGBA, GL_UNSIGNED_BYTE, data);
    GLFunctions::instance().glGenerateMipmap(GL_TEXTURE_2D);

    m_width  = w;
    m_height = h;
    return true;
}

//静态工厂方法: 封装从图像文件解码并创建纹理过程。设为静态原因：无须创建实例
std::unique_ptr<Texture> Texture::fromFile(const std::string& filepath) {
    // 1. 自动检测文件格式（通过魔数）
    FREE_IMAGE_FORMAT fif = FreeImage_GetFileType(filepath.c_str(), 0);
    if (fif == FIF_UNKNOWN)
        fif = FreeImage_GetFIFFromFilename(filepath.c_str());  // 魔数失败，靠扩展名
    if (fif == FIF_UNKNOWN) {
        printf("[Texture] 无法识别文件格式: %s\n", filepath.c_str());
        return nullptr;
    }

    // 2. 加载图像
    FIBITMAP* bitmap = FreeImage_Load(fif, filepath.c_str());
    if (!bitmap) {
        printf("[Texture] 加载失败: %s\n", filepath.c_str());
        return nullptr;
    }

    // 3. 统一转为 32 位 RGBA
    FIBITMAP* bitmap32 = FreeImage_ConvertTo32Bits(bitmap);
    FreeImage_Unload(bitmap);
    if (!bitmap32) {
        printf("[Texture] 转换为32位失败: %s\n", filepath.c_str());
        return nullptr;
    }

    int w = (int)FreeImage_GetWidth(bitmap32);
    int h = (int)FreeImage_GetHeight(bitmap32);

    // 4. 交换 R/B 通道（FreeImage 在 Windows 上是 BGRA，OpenGL 需要 RGBA）
    unsigned char* pixels = FreeImage_GetBits(bitmap32);
    for (int i = 0; i < w * h; i++)
        std::swap(pixels[i * 4 + 0], pixels[i * 4 + 2]);

    // 5. 创建 OpenGL 纹理
    auto tex = std::make_unique<Texture>();
    bool ok = tex->create(pixels, w, h);
    FreeImage_Unload(bitmap32);

    if (!ok) {
        printf("[Texture] OpenGL 纹理创建失败\n");
        return nullptr;
    }

    printf("[Texture] 加载成功: %dx%d - %s\n", w, h, filepath.c_str());
    return tex;
}
