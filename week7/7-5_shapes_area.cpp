// 7-5  继承：基类 Shape，派生 Rectangle 和 Circle，二者都有 getArea()；
//      再以 Rectangle 派生 Square（正方形）。完善各成员与 main 测试。
// 说明：为支持多态，把 getArea() 设为虚函数并提供虚析构。
#include <iostream>
using namespace std;

const double PI = 3.1415926;

// 基类：抽象图形
class Shape {
public:
    virtual double getArea() const = 0;   // 纯虚：求面积，由派生类实现
    virtual void display() const = 0;     // 纯虚：显示信息
    virtual ~Shape() {}                   // 虚析构：便于通过基类指针安全删除派生对象
};

// 矩形
class Rectangle : public Shape {
protected:
    double width, height;                 // 用 protected，便于 Square 复用
public:
    Rectangle(double w = 0, double h = 0) : width(w), height(h) {}
    double getArea() const override { return width * height; }
    void display() const override {
        cout << "Rectangle(" << width << " x " << height << "), area=" << getArea() << endl;
    }
};

// 圆
class Circle : public Shape {
protected:
    double radius;
public:
    explicit Circle(double r = 0) : radius(r) {}
    double getArea() const override { return PI * radius * radius; }
    void display() const override {
        cout << "Circle(r=" << radius << "), area=" << getArea() << endl;
    }
};

// 正方形：继承 Rectangle，边长相等
class Square : public Rectangle {
public:
    explicit Square(double side = 0) : Rectangle(side, side) {}
    void display() const override {
        cout << "Square(side=" << width << "), area=" << getArea() << endl;
    }
};

int main() {
    Rectangle rect(4, 5);
    Circle cir(3);
    Square sq(6);

    rect.display();
    cir.display();
    sq.display();

    // 多态测试：基类指针数组统一调用
    cout << "\n通过基类指针调用 getArea():" << endl;
    Shape* shapes[] = { &rect, &cir, &sq };
    for (Shape* s : shapes) {
        cout << "area = " << s->getArea() << endl;
    }
    return 0;
}
