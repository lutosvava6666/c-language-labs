// 6-18  指针错误分析：内存泄漏
// 原程序问题：
//   int fn1(){ int *p = new int(5); return *p; }
//   fn1 中用 new 分配了堆内存，但只返回了值 *p，指针 p 随即丢失，
//   这块堆内存再也无法被 delete -> 内存泄漏。
//
// 改正思路：
//   方案一（推荐）：不需要动态分配，直接用栈变量返回值即可；
//   方案二：确实要 new，则必须由调用方拿到指针并负责 delete，
//           或者在函数内部使用完立即 delete。
#include <iostream>
using namespace std;

// 方案一：用栈对象，无需 new，从根本上避免泄漏
int fn1() {
    int value = 5;
    return value;
}

// 方案二演示：若坚持用 new，函数内使用后及时释放
int fn2() {
    int* p = new int(5);
    int result = *p;   // 取出值
    delete p;          // 用完立即释放
    p = nullptr;       // 置空，避免悬垂指针
    return result;
}

int main() {
    int a = fn1();
    cout << "the value of a is: " << a << endl;
    int b = fn2();
    cout << "the value of b is: " << b << endl;
    return 0;
}
