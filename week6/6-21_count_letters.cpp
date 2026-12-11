// 6-21  统计一条英文句子中字母的个数
// 编写函数统计字母个数（只统计 A-Z / a-z），主程序中完成输入输出。
// 用 getline 读取整行（可含空格）；用 isalpha 判断字母。
#include <iostream>
#include <string>
#include <cctype>             // isalpha
using namespace std;

// 统计字符串 s 中英文字母的个数
int countLetters(const string& s) {
    int count = 0;
    for (char ch : s) {
        // ch 可能为负的有符号 char，先转成 unsigned char 再交给 isalpha，行为才安全
        if (isalpha(static_cast<unsigned char>(ch))) {
            ++count;
        }
    }
    return count;
}

int main() {
    cout << "请输入一条英文句子: ";
    string sentence;
    getline(cin, sentence);    // 读取整行，保留空格

    cout << "字母个数: " << countLetters(sentence) << endl;
    return 0;
}
