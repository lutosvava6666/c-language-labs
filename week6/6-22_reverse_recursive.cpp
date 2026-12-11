// 6-22  void reverse(string &s)：用递归函数使字符串 s 倒序
// 思路：递归地交换首尾字符，逐步向中间收缩。
//       reverseCore(s, left, right)：
//         若 left >= right 递归结束；否则交换 s[left] 与 s[right]，
//         再递归处理 [left+1, right-1]。
#include <iostream>
#include <string>
#include <utility>            // swap
using namespace std;

// 递归核心：对区间 [left, right] 做首尾交换
void reverseCore(string& s, size_t left, size_t right) {
    if (left >= right) return;              // 递归终止条件：区间长度 0 或 1
    swap(s[left], s[right]);                // 交换首尾
    reverseCore(s, left + 1, right - 1);    // 递归处理内层的子串
}

// 对外接口：对整串倒序
void reverse(string& s) {
    if (!s.empty()) {
        reverseCore(s, 0, s.size() - 1);
    }
}

int main() {
    string s;
    cout << "请输入字符串: ";
    getline(cin, s);
    cout << "原字符串: " << s << endl;
    reverse(s);
    cout << "倒序后:   " << s << endl;
    return 0;
}
