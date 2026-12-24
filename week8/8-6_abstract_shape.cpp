// 8-6  抽象类 Shape，派生 Rectangle 和 Circle，
//      二者都有计算面积 getArea() 和周长 getPerim() 的函数。
//      完善主函数测试。
// 说明：含纯虚函数的类是抽象类，不能实例化，只能作为基类；派生类须实现全部纯虚函数。
#include <iostream>
using namespace std;

const double PI = 3.1415926;

// 抽象基类
class Shape {
public:
    virtual double getArea()  const = 0;   // 纯虚函数：面积
    virtual double getPerim() const = 0;   // 纯虚函数：周长
    virtual void display()   const = 0;   // 显示信息
    virtual ~Shape() {}
};

// 矩形
class Rectangle : public Shape {
private:
    double width, height;
public:
    Rectangle(double w = 0, double h = 0) : width(w), height(h) {}
    double getArea()  const override { return width * height; }
    double getPerim() const override { return 2 * (width + height); }
    void display() const override {
        cout << "Rectangle(" << width << " x " << height << ")  面积=" << getArea()
             << "  周长=" << getPerim() << endl;
    }
};

// 圆
class Circle : public Shape {
private:
    double radius;
public:
    explicit Circle(double r = 0) : radius(r) {}
    double getArea()  const override { return PI * radius * radius; }
    double getPerim() const override { return 2 * PI * radius; }
    void display() const override {
        cout << "Circle(r=" << radius << ")  面积=" << getArea()
             << "  周长=" << getPerim() << endl;
    }
};

int main() {
    Rectangle rect(4, 5);
    Circle cir(3);

    rect.display();
    cir.display();

    // 多态：通过抽象基类指针统一操作
    cout << "\n通过 Shape* 调用:" << endl;
    Shape* shapes[] = { &rect, &cir };
    for (Shape* s : shapes) {
        cout << "面积=" << s->getArea() << ", 周长=" << s->getPerim() << endl;
    }
    return 0;
}
