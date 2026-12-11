// 7-11  基类 BaseClass 派生 DerivedClass，二者都有 fn1()、fn2()。
// 在主函数中声明一个 DerivedClass 对象，分别用：
//   (1) 派生类对象  (2) 基类指针  (3) 派生类指针
// 调用 fn1()、fn2()，观察运行结果。
//
// 关键：把基类函数设为 virtual，派生类 override，才能通过基类指针体现多态；
//       若不加 virtual，通过基类指针调用的是基类版本（静态绑定）。
#include <iostream>
using namespace std;

class BaseClass {
public:
    virtual void fn1() { cout << "BaseClass::fn1()" << endl; }
    virtual void fn2() { cout << "BaseClass::fn2()" << endl; }
    virtual ~BaseClass() {}
};

class DerivedClass : public BaseClass {
public:
    void fn1() override { cout << "DerivedClass::fn1()" << endl; }
    void fn2() override { cout << "DerivedClass::fn2()" << endl; }
};

int main() {
    DerivedClass obj;                 // 一个派生类对象
    BaseClass* pb = &obj;             // 基类指针指向派生类对象
    DerivedClass* pd = &obj;          // 派生类指针指向该对象

    cout << "(1) 用 DerivedClass 对象调用:" << endl;
    obj.fn1(); obj.fn2();             // 派生类版本

    cout << "\n(2) 用 BaseClass* 调用:" << endl;
    pb->fn1(); pb->fn2();             // 因 virtual，实际调用派生类版本（多态）

    cout << "\n(3) 用 DerivedClass* 调用:" << endl;
    pd->fn1(); pd->fn2();             // 派生类版本

    cout << "\n补充：若想强制调用基类版本，可加作用域限定:" << endl;
    pb->BaseClass::fn1();             // 基类版本（绕过虚机制）
    return 0;
}
