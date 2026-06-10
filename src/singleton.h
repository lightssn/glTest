#pragma once

// ============================================================
// 单例模式基类模板 (Singleton Pattern)
// 使用 C++11 线程安全的局部静态变量实现
// 用法: class MyClass : public Singleton<MyClass> { ... };
// ============================================================

template<typename T>
class Singleton {
public:
    static T& instance() {
        static T inst;
        return inst;
    }

    Singleton(const Singleton&) = delete;
    Singleton& operator=(const Singleton&) = delete;

protected:
    Singleton() = default;
    virtual ~Singleton() = default;
};
