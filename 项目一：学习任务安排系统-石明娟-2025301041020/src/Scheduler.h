#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "Task.h"
#include <string>
#include <vector>

// 优先级计算结果：保留各项分值，便于在界面上解释“为什么排前面”
struct PriorityInfo {
    int taskId = 0;
    int daysLeft = 0;       // 截止日期 - 今天（负数为逾期）
    double urgency = 0.0;   // 紧迫度 U
    double importance = 0.0;// 重要度分 I = 重要程度 * 10
    double score = 0.0;     // 综合优先级 P = 0.65*U + 0.35*I
    std::string level;      // 逾期等级标签
};

struct ScheduleItem {
    int taskId = 0;
    std::string course, title;
    Date deadline;
    double hours = 0.0;
    int importance = 3;
    double priority = 0.0;
    std::string reason;     // 安排理由
};

struct UnscheduledItem {
    int taskId = 0;
    std::string course, title;
    double hours = 0.0;
    double priority = 0.0;
    std::string reason;     // 未安排原因
};

struct ScheduleResult {
    Date today;
    double availableHours = 0.0;
    double usedHours = 0.0;
    std::string method;
    std::vector<ScheduleItem> scheduled;
    std::vector<UnscheduledItem> unscheduled;
    int dependencyViolations = 0;   // 依赖冲突数（0 表示均满足）
    std::string violationDetail;

    double totalPriority() const;
    int completedCount() const { return static_cast<int>(scheduled.size()); }
    double utilization() const {
        return availableHours > 0 ? usedHours / availableHours * 100.0 : 0.0;
    }
    std::string toText() const;     // 可保存为结果文件的文本
};

// 核心算法模块：优先级计算、贪心排程、0/1 背包对照与依赖检查
class Scheduler {
public:
    static PriorityInfo computePriority(const Task& t, const Date& today);
    static std::string priorityFormula();

    // 按优先级从高到低依次安排，时间不足时给出未安排原因
    static ScheduleResult greedySchedule(const std::vector<Task>& tasks, const Date& today,
                                         double availableHours, bool useDependencies);

    // 以 0.5 小时为单位做 0/1 背包，最大化已安排任务的优先级总分
    static ScheduleResult knapsackSchedule(const std::vector<Task>& tasks, const Date& today,
                                           double availableHours, bool useDependencies);

    // 检查所选任务集合中每个任务的前置依赖是否满足
    static bool checkDependencies(const std::vector<Task>& allTasks,
                                  const std::vector<int>& chosenIds, std::string& detail);

    // 输出两种方法的对照表
    static std::string compareText(const ScheduleResult& g, const ScheduleResult& k);
};

#endif
