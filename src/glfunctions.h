#pragma once
#include <QOpenGLFunctions_3_3_Core>
#include <cstdio>

//单例封装QOpenGLFunctions_3_3_Core
//
// 生命周期管理:
//   使用堆分配 + 显式销毁，避免函数级静态对象在程序静态析构阶段
//   才析构，而此时 OpenGL context 已被 QOpenGLWidget 销毁，
//   导致 ~QOpenGLFunctions_3_3_Core() 访问已释放的内部函数解析表
//   （debug 模式触发 "d_1_0_Core->refs.loadRelaxed()" 断言）。
//
// 正确用法:
//   GLFunctions::init()  — 在 OpenGL context 下初始化
//   GLFunctions::instance() — 全局访问
//   GLFunctions::destroy() — 在 OpenGL context 销毁前调用
//     （由 GLWidget::~GLWidget() 负责调用）
//
// 必须在拥有 OpenGL context 的线程中调用 init() 初始化，
// 之后可在任意位置通过 GLFunctions::instance() 调用 OpenGL 函数
// 例: GLFunctions::instance().glGenVertexArrays(1, &vao);

class GLFunctions : public QOpenGLFunctions_3_3_Core {
    GLFunctions() = default;
    ~GLFunctions() override = default;
    inline static GLFunctions* s_instance = nullptr;
    public:
        // 初始化函数指针（需在 OpenGL context 下调用）
        static bool init() {
            if (!s_instance) {
                s_instance = new GLFunctions();
                return s_instance->initializeOpenGLFunctions();
                }
            return true;
            }

        static GLFunctions& instance() {
            return *s_instance;
            }

        // 在 OpenGL context 销毁前显式释放（由 GLWidget 析构时调用）
        static void destroy() {
            delete s_instance;
            s_instance = nullptr;
            }
    };
