#ifndef TASK_H
#define TASK_H

#include "Date.h"
#include <string>
#include <vector>

// 任务实体：集中保存课程、截止日期、预计用时、重要程度、完成状态与前置依赖。
// 一条任务在数据文件中对应一行，字段之间用 '|' 分隔。
class Task {
public:
    int id = 0;
    std::string course;      // 所属课程
    std::string title;       // 任务名称
    Date deadline;           // 截止日期
    double hours = 0.0;      // 预计用时（小时，>0，建议 0.5 的整数倍）
    int importance = 3;      // 重要程度 1~5，5 最高
    bool done = false;       // 完成状态
    std::vector<int> deps;   // 前置任务 ID 列表（可选拓展）

    std::string statusText() const { return done ? "已完成" : "未完成"; }
    std::string depsText() const;  // 以 ';' 连接，如 "1;3"

    std::string toLine() const;
    // 从数据行解析；失败时通过 err 返回原因
    static bool fromLine(const std::string& line, Task& out, std::string& err);
    static bool validate(const Task& t, std::string& err);
};

#endif
