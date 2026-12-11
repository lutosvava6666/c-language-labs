// 6-17  指针错误分析：未初始化的指针（野指针）
// 原程序问题：
//   int *p;      // p 未初始化，其值是一个随机的非法地址
//   *p = 9;      // 向随机地址写入 -> 未定义行为，可能破坏其他数据或导致崩溃
// 教训：指针在解引用前必须先指向一块合法、已分配的内存。
#include <iostream>
using namespace std;

int main() {
    // 改正：让 p 指向一个已存在的变量（合法内存）后再解引用
    int value = 0;
    int* p = &value;           // p 指向 value
    *p = 9;                    // 合法：修改 value
    cout << "the value at p: " << *p << endl;  // 9
    return 0;
}
