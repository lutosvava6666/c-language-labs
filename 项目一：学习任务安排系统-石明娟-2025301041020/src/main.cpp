// 项目一：学习任务安排系统
// 武汉大学人工智能学院《高级语言程序设计》综合实验大作业
// 编译: g++ -std=c++17 -Wall -Wextra -O2 src/*.cpp -o TaskScheduler.exe
#include "ConsoleUI.h"
#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <clocale>
#include <windows.h>
#include <shellapi.h>
#endif

#ifdef _WIN32
static std::string wideToUtf8(const std::wstring& w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(n > 0 ? n - 1 : 0, '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr);
    return s;
}
#endif

static void printHelp() {
    std::cout << "用法: TaskScheduler [选项]\n"
              << "  --today=YYYY-MM-DD  指定演示日期（用于可复现测试，优先于 data/config.txt）\n"
              << "  --data=目录         指定数据目录（默认自动查找 data 目录）\n"
              << "  --sample            当数据文件不存在时自动载入内置示例数据\n"
              << "  --help              显示本说明\n";
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
#ifdef _WIN32
    // 使窄字符路径与 UTF-8 中文目录兼容（ MinGW / UCRT ）
    std::setlocale(LC_ALL, ".UTF8");
#endif
    AppOptions opt;
    std::vector<std::string> args;
#ifdef _WIN32
    int nArgs = 0;
    LPWSTR* wargv = CommandLineToArgvW(GetCommandLineW(), &nArgs);
    if (wargv) {
        for (int i = 0; i < nArgs; ++i) args.push_back(wideToUtf8(wargv[i]));
        LocalFree(wargv);
    }
#else
    for (int i = 0; i < argc; ++i) args.push_back(argv[i]);
#endif
    for (size_t i = 1; i < args.size(); ++i) {
        std::string a = args[i];
        if (a.rfind("--today=", 0) == 0) opt.todayOverride = a.substr(8);
        else if (a.rfind("--data=", 0) == 0) opt.dataDir = a.substr(7);
        else if (a == "--sample") opt.loadSampleIfMissing = true;
        else if (a == "--help" || a == "-h") { printHelp(); return 0; }
        else {
            std::cout << "未知参数: " << a << "\n";
            printHelp();
            return 1;
        }
    }
    TaskManager mgr;
    ConsoleUI ui(mgr);
    ui.run(opt);
    return 0;
}
