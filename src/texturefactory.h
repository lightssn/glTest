#pragma once

#include <memory>
#include <string>
#include "texture.h"

// ============================================================
// 纹理工厂 (Factory Pattern)
//
// 职责:
//   1. 根据文件路径检测图像格式（jpg/png/bmp/tga/gif 等）
//   2. 使用 FreeImage 库解码图像数据
//   3. 创建并返回 Texture 对象
//
// 客户端无需关心文件格式细节，工厂封装了所有差异
// ============================================================

class TextureFactory {
public:
    // 从图像文件创建纹理
    // 支持格式: JPEG, PNG, BMP, TGA, GIF, TIFF 等
    // 返回 nullptr 表示加载失败
    std::unique_ptr<Texture> createFromFile(const std::string& filepath);

    // 从内存加载（预留接口，展示工厂模式的扩展性）
    // std::unique_ptr<Texture> createFromMemory(const unsigned char* data, size_t len);
};
