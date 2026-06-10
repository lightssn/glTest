#pragma once

#include <QOpenGLFunctions_3_3_Core>
#include "singleton.h"

// ============================================================
// OpenGL 3.3 Core 函数单例 (Singleton Pattern)
// 封装 Qt 的 QOpenGLFunctions_3_3_Core，全局唯一访问点
//
// 必须在拥有 OpenGL context 的线程中调用 init() 初始化，
// 之后可在任意位置通过 GLFunctions::instance() 调用 OpenGL 函数
//
// 例: GLFunctions::instance().glGenVertexArrays(1, &vao);
//
// 注意: 不要定义 `#define GL GLFunctions::instance()` 宏，
//       因为 Qt 头文件中大量使用 GL 前缀（如 GLint, GLuint 等），
//       宏展开会导致编译错误。
// ============================================================

class GLFunctions : public QOpenGLFunctions_3_3_Core
                  , public Singleton<GLFunctions>
{
    friend class Singleton<GLFunctions>;

public:
    // 初始化函数指针（需在 OpenGL context 下调用）
    bool init() { return initializeOpenGLFunctions(); }

private:
    GLFunctions() = default;
    ~GLFunctions() override = default;
};
