// 5-13（文件二：在另一个文件中实现 main 函数）
// 编译运行：g++ 5-13_friend_main.cpp -o 5-13_friend && ./5-13_friend
#include <iostream>
#include "5-13_friend.h"
using namespace std;

int main() {
    X x(0);
    cout << "初始值: " << x.getI() << endl;      // 0

    Y y;
    y.g(&x);
    cout << "Y::g 加1后: " << x.getI() << endl;  // 1

    Z z;
    z.f(&x);
    cout << "Z::f 加5后: " << x.getI() << endl;  // 6

    h(&x);
    cout << "h 加10后: " << x.getI() << endl;    // 16

    // 验证：非友元无法通过编译（下面这行若去掉注释会报错，因为 i 是私有的）
    // x.i = 100;
    return 0;
}
