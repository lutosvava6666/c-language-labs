// 5-13（文件一：在一个文件中定义和实现类）
// 要求：
//   类 X 有私有成员 i；
//   Y 的成员函数 g(X*) 是 X 的友元函数，实现对 X 的成员 i 加 1；
//   类 Z 是 X 的友元类，其成员函数 f(X*) 实现对 i 加 5；
//   函数 h(X*) 是 X 的友元函数，实现对 i 加 10。
#ifndef FRIEND_H
#define FRIEND_H

#include <iostream>
using namespace std;

class X;                       // 前向声明，便于 Y、Z 中以 X* 作参数

class Y {
public:
    void g(X* px);             // 声明（稍后定义为 X 的友元）
};

class Z {
public:
    void f(X* px);             // 友元类 Z 的成员函数，可访问 X 的私有成员
};

void h(X* px);                 // 普通友元函数声明

class X {
private:
    int i;                     // 私有成员
public:
    explicit X(int v = 0) : i(v) {}
    int getI() const { return i; }

    // ---- 三种友元声明 ----
    friend void Y::g(X* px);   // ① 另一个类的成员函数作友元
    friend class Z;            // ② 友元类：Z 的所有成员都是 X 的友元
    friend void h(X* px);      // ③ 普通函数作友元
};

// ---- 实现（放在头文件故用 inline，避免多处包含时重复定义）----
inline void Y::g(X* px) { if (px) px->i += 1; }   // 加 1
inline void Z::f(X* px) { if (px) px->i += 5; }   // 加 5
inline void h(X* px)     { if (px) px->i += 10; }  // 加 10

#endif
