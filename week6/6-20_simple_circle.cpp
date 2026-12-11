// 6-20  SimpleCircle 简单圆类
// 数据成员 int* itsRadius 指向存放半径值的内存；
// 需自行管理这块动态内存，实现构造/析构/拷贝构造/赋值运算符（深拷贝），
// 以及 get/set 半径、求周长面积等操作，并测试。
#include <iostream>
using namespace std;

const double PI = 3.1415926;

class SimpleCircle {
private:
    int* itsRadius;            // 指向半径值的指针

public:
    // 构造函数：分配内存并初始化半径
    SimpleCircle(int r = 0) : itsRadius(new int(r)) {}

    // 拷贝构造函数：深拷贝（重新分配一块内存，避免两个对象共享同一块堆内存）
    SimpleCircle(const SimpleCircle& other)
        : itsRadius(new int(*other.itsRadius)) {}

    // 赋值运算符：先判断是否自赋值，再深拷贝
    SimpleCircle& operator=(const SimpleCircle& other) {
        if (this != &other) {                 // 防止 s = s
            *itsRadius = *other.itsRadius;    // 两块内存都已存在，直接复制值
        }
        return *this;
    }

    // 析构函数：释放动态内存，并把指针置空
    ~SimpleCircle() {
        delete itsRadius;
        itsRadius = nullptr;
    }

    // ---- 各种操作 ----
    int getRadius() const { return *itsRadius; }
    void setRadius(int r) { *itsRadius = r; }
    double getCircumference() const { return 2 * PI * (*itsRadius); } // 周长
    double getArea() const { return PI * (*itsRadius) * (*itsRadius); } // 面积
    void display() const {
        cout << "radius=" << *itsRadius
             << ", circumference=" << getCircumference()
             << ", area=" << getArea() << endl;
    }
};

int main() {
    SimpleCircle c1(3);
    cout << "c1: "; c1.display();

    SimpleCircle c2(c1);       // 调用拷贝构造（深拷贝）
    cout << "c2(拷贝c1): "; c2.display();

    c2.setRadius(5);           // 修改 c2 不应影响 c1
    cout << "c2 改半径为5后: "; c2.display();
    cout << "c1(不受影响): "; c1.display();

    SimpleCircle c3;
    c3 = c1;                   // 调用赋值运算符
    cout << "c3(赋值c1): "; c3.display();

    return 0;
}
