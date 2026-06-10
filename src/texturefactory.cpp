#include "texturefactory.h"
#include <cstdio>
#include <vector>

// FreeImage 库头文件
#include <FreeImage.h>

// ============================================================
// TextureFactory 实现
//
// 使用 FreeImage 库加载多种格式的图像文件，
// 转换为 RGBA 格式后创建 OpenGL 纹理
// ============================================================

std::unique_ptr<Texture> TextureFactory::createFromFile(const std::string& filepath) {
    // 1. 自动检测文件格式
    FREE_IMAGE_FORMAT fif = FreeImage_GetFileType(filepath.c_str(), 0);
    if (fif == FIF_UNKNOWN) {
        // 检测失败，根据文件扩展名判断
        fif = FreeImage_GetFIFFromFilename(filepath.c_str());
    }
    if (fif == FIF_UNKNOWN) {
        printf("[TextureFactory] 无法识别文件格式: %s\n", filepath.c_str());
        return nullptr;
    }

    // 2. 加载图像
    FIBITMAP* bitmap = FreeImage_Load(fif, filepath.c_str());
    if (!bitmap) {
        printf("[TextureFactory] 加载失败: %s\n", filepath.c_str());
        return nullptr;
    }

    // 3. 转换为 32 位 RGBA（统一格式方便上传到 GPU）
    FIBITMAP* bitmap32 = FreeImage_ConvertTo32Bits(bitmap);
    FreeImage_Unload(bitmap);  // 释放原始图像

    if (!bitmap32) {
        printf("[TextureFactory] 转换为32位失败: %s\n", filepath.c_str());
        return nullptr;
    }

    int width  = static_cast<int>(FreeImage_GetWidth(bitmap32));
    int height = static_cast<int>(FreeImage_GetHeight(bitmap32));

    // 4. 获取像素数据并交换 R/B 通道
    // FreeImage 在 Windows 上使用 BGRA 顺序，OpenGL 需要 RGBA
    unsigned char* pixels = FreeImage_GetBits(bitmap32);
    for (int i = 0; i < width * height; ++i) {
        std::swap(pixels[i * 4 + 0], pixels[i * 4 + 2]);  // B ↔ R
    }

    // 5. 创建 OpenGL 纹理
    auto texture = std::make_unique<Texture>();
    bool ok = texture->create(pixels, width, height);

    FreeImage_Unload(bitmap32);

    if (!ok) {
        printf("[TextureFactory] OpenGL纹理创建失败\n");
        return nullptr;
    }

    printf("[TextureFactory] 加载成功: %dx%d - %s\n", width, height, filepath.c_str());
    return texture;
}
