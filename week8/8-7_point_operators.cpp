// 8-7  对类 Point 重载 “++”（自增）、“--”（自减）运算符，
//      要求同时重载前缀和后缀形式。
// 区分方法：
//   前缀：Point& operator++()      —— 无参，先改变自身再返回自身引用；
//   后缀：Point  operator++(int)   —— 带一个哑元 int 参数（仅用于区分），
//                                      返回改变前的临时副本。
//   “--” 同理。
#include <iostream>
using namespace std;

class Point {
private:
    int x, y;
public:
    Point(int x = 0, int y = 0) : x(x), y(y) {}

    // 前缀 ++：先自增，返回自身引用
    Point& operator++() {
        ++x; ++y;
        return *this;
    }
    // 后缀 ++：返回自增前的副本（哑元 int 区分前缀/后缀）
    Point operator++(int) {
        Point temp(*this);     // 保存旧值
        ++x; ++y;              // 自身自增
        return temp;           // 返回旧值
    }

    // 前缀 --
    Point& operator--() {
        --x; --y;
        return *this;
    }
    // 后缀 --
    Point operator--(int) {
        Point temp(*this);
        --x; --y;
        return temp;
    }

    void display() const { cout << "(" << x << ", " << y << ")"; }
};

int main() {
    Point p(1, 2);
    cout << "初始: "; p.display(); cout << endl;

    ++p; cout << "前缀++p 后: "; p.display(); cout << endl;   // (2,3)
    p++; cout << "后缀p++ 后: "; p.display(); cout << endl;   // (3,4)

    --p; cout << "前缀--p 后: "; p.display(); cout << endl;   // (2,3)
    p--; cout << "后缀p-- 后: "; p.display(); cout << endl;   // (1,2)

    // 验证前后缀返回值的区别
    Point a(5, 5), b(5, 5);
    Point r1 = ++a;   // r1 为自增后的 a（引用别名效果）
    Point r2 = b++;   // r2 为自增前的 b 的副本
    cout << "r1 = ++a -> r1"; r1.display(); cout << ", a"; a.display(); cout << endl;
    cout << "r2 = b++ -> r2"; r2.display(); cout << ", b"; b.display(); cout << endl;

    return 0;
}
