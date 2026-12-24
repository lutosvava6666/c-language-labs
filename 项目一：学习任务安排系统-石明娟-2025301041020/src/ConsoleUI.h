#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include "TaskManager.h"
#include <string>

struct AppOptions {
    std::string dataDir;        // --data=
    std::string todayOverride;  // --today=YYYY-MM-DD
    bool loadSampleIfMissing = false;  // --sample
};

// 控制台菜单交互层：只负责输入输出与流程调度，不直接实现排程算法。
class ConsoleUI {
public:
    explicit ConsoleUI(TaskManager& mgr) : mgr_(mgr) {}
    void run(const AppOptions& opt);

private:
    TaskManager& mgr_;
    bool eof_ = false;
    std::string lastResultText_;

    // 输入辅助：遇到非法输入提示重试；遇到输入流结束返回 false
    bool readLine(const std::string& prompt, std::string& out);
    bool readInt(const std::string& prompt, int minV, int maxV, int& out);
    bool readDouble(const std::string& prompt, double minV, double maxV, double& out);
    bool readDate(const std::string& prompt, Date& out);
    bool readYesNo(const std::string& prompt, bool& out);

    void printBanner();
    void printMainMenu();
    void printTaskTable(const std::vector<const Task*>& list);
    void printTaskDetail(const Task& t);
    void printPriorityTable();

    void menuTaskManage();
    void menuQueryStats();
    void menuSchedule();
    void menuCompare();
    void menuDataSettings();

    bool inputTask(int fixedId, Task& out);  // 表单录入/修改
    bool inputDeps(int selfId, std::vector<int>& out);
    void loadSampleData();
};

#endif
