// 5-7  静态数据成员与静态成员函数
// 定义一个 Cat 类，用静态成员 numOfCats 记录存活个体数，
// 用静态成员函数 getNumOfCats() 读取；构造时 +1，析构时 -1。
#include <iostream>
using namespace std;

class Cat {
private:
    static int numOfCats;   // 静态数据成员：所有对象共享同一份，不属于某个具体对象

public:
    Cat()  { ++numOfCats; } // 每创建一个对象，计数加一
    ~Cat() { --numOfCats; } // 每销毁一个对象，计数减一
    Cat(const Cat&) { ++numOfCats; } // 拷贝构造也算创建一个对象

    // 静态成员函数：无 this 指针，可通过 类名:: 直接调用
    static int getNumOfCats() { return numOfCats; }
};

// 静态数据成员必须在类外定义并初始化（这是唯一一次定义，分配存储空间）
int Cat::numOfCats = 0;

int main() {
    cout << "初始: " << Cat::getNumOfCats() << " 只猫" << endl;

    Cat a;
    cout << "创建 a 后: " << Cat::getNumOfCats() << " 只猫" << endl;

    {
        Cat b, c;                              // 局部作用域内创建两个对象
        cout << "创建 b、c 后: " << Cat::getNumOfCats() << " 只猫" << endl;
    }                                          // b、c 离开作用域被析构
    cout << "b、c 销毁后: " << Cat::getNumOfCats() << " 只猫" << endl;

    return 0;
}
