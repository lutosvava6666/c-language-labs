// 7-15  下列程序能得到预期结果吗？如何避免类似问题？
//
// 原程序：
//   struct Base1{int x;};  struct Base2{float y;};
//   struct Derived:Base1,Base2{};
//   Derived *pd = new Derived;  pd->x=1; pd->y=2.0f;
//   void *pv = pd;
//   Base2 *pb = static_cast<Base2 *>(pv);   // 错误根源
//   cout << pd->y << " " << pb->y << endl;
//   delete pb;                              // 第二个错误
//
// 问题分析：
//   ① Derived 多重继承的内存布局：Base1 在偏移 0，Base2 在偏移 4。
//      pd 转 void* 得到的是 Derived 起始地址（即 Base1 处）；再 static_cast 成
//      Base2* 时【不会】自动加上 Base2 的偏移量，pb 因此指向错误位置，
//      pb->y 读到的其实是 x 的字节，结果错误。
//      正确做法：由 Derived* 直接转换为 Base2*（编译器会做偏移调整），
//      或 static_cast<Base2*>(pd)。
//   ② delete pb 不对：pb 并非 new 返回的起始地址，且 Base2 无虚析构函数，
//      会造成未定义行为（崩溃/泄漏）。应 delete 原始指针 pd，并给基类虚析构。
//
// 下面给出改正后的完整可运行程序。
#include <iostream>
using namespace std;

struct Base1 { int x; virtual ~Base1() {} };
struct Base2 { float y; virtual ~Base2() {} };
struct Derived : Base1, Base2 {};

int main() {
    Derived* pd = new Derived;
    pd->x = 1;
    pd->y = 2.0f;

    // 正确：直接从 Derived* 转换，编译器自动把指针调整到 Base2 子对象处
    Base2* pb = pd;                       // 等价 static_cast<Base2*>(pd)

    cout << "pd->y = " << pd->y << endl;  // 2
    cout << "pb->y = " << pb->y << endl;  // 2（与 pd->y 一致）

    delete pd;                            // 删除原始指针（有虚析构，安全）
    pd = nullptr;
    return 0;
}
