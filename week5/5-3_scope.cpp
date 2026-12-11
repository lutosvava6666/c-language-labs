// 5-3  变量作用域与同名屏蔽（shadowing）
// 考察点：全局变量 vs 局部变量；函数内同名局部变量会“屏蔽”全局变量。
#include <iostream>
using namespace std;

int x = 5, y = 7;   // 全局变量（文件作用域）

void myFunction() {
    int y = 10;     // 局部 y：屏蔽全局 y；本函数内看不到全局 y，但全局 x 仍可见
    cout << "x from myFunction " << x << "\n";  // x = 5（全局）
    cout << "y from myFunction " << y << "\n";  // y = 10（局部）
}

int main() {
    cout << "x from main " << x << "\n";        // 5
    cout << "y from main " << y << "\n";        // 7
    myFunction();                                // 调用后才出现 5 / 10
    cout << "Back from myFunction!\n\n";
    cout << "x from main " << x << "\n";        // 5（全局未被修改）
    cout << "y from main " << y << "\n";        // 7（局部 y 生的作用域已结束，恢复全局值）
    return 0;
}

/*
【运行结果】
    x from main 5
    y from main 7
    x from myFunction 5
    y from myFunction 10
    Back from myFunction!

    x from main 5
    y from main 7

【分析】myFunction 内的局部 y 屏蔽了全局 y，但只在该函数内有效；
        函数返回后局部 y 销毁，main 中访问的仍是全局 y=7。全程 x 都是全局的 5。
*/
