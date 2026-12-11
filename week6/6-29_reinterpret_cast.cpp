// 6-29  指针安全性问题分析：错误的 reinterpret_cast
// 原程序：
//   int arr[] = {1,2,3};
//   double *p = reinterpret_cast<double *>(&arr[0]);
//   *p = 5;
//   cout << arr[0] << " " << arr[1] << " " << arr[2] << endl;
//
// 问题所在：
//   arr 的每个元素是 int（通常 4 字节），整块只有 12 字节。
//   把 arr[0] 的地址强行解释成 double* 后，*p=5 会按 double（通常 8 字节）
//   写入 —— 覆盖了 arr[0] 和 arr[1] 的内存，破坏了 arr[1] 的值；
//   同时违反严格别名规则（strict aliasing），属于未定义行为，结果不可预期。
// 教训：不要用 reinterpret_cast 把一种类型的指针强转成另一种类型去解引用/写入。
#include <iostream>
using namespace std;

int main() {
    // ---- 演示原问题（用 memcpy 复制字节来“可视化”覆盖效果，避免直接 UB）----
    int arr[] = {1, 2, 3};
    cout << "原始 arr: " << arr[0] << " " << arr[1] << " " << arr[2] << endl;

    double d = 5.0;
    // 若真做 *reinterpret_cast<double*>(&arr[0]) = 5.0，
    // 会把 d 的 8 个字节写到只够放 2 个 int 的位置上，覆盖 arr[1]。
    // 这里仅示意：写入 8 字节需要 arr 至少提供 8 字节空间，且类型必须匹配。
    (void)d;   // 避免未使用警告

    // ---- 正确做法：类型匹配 ----
    // 想改 int 数组元素，就用 int*：
    int* p = &arr[0];
    *p = 5;                       // 合法：只改 arr[0]
    cout << "用 int* 改 arr[0]=5 后: "
         << arr[0] << " " << arr[1] << " " << arr[2] << endl;

    // 想要一个 double，就定义真正的 double 变量：
    double realDouble = 5.0;
    double* dp = &realDouble;
    cout << "真正的 double: " << *dp << endl;

    return 0;
}
