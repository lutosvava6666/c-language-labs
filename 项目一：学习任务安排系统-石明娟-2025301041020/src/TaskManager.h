#ifndef TASK_MANAGER_H
#define TASK_MANAGER_H

#include "Task.h"
#include <string>
#include <vector>

// 任务数据管理层：负责内存中的任务集合、CRUD、查询统计与文件读写。
// 与菜单交互、核心排程算法分离，便于单独测试与修改。
class TaskManager {
public:
    TaskManager();

    // 解析数据目录（相对路径，不依赖绝对路径）
    static std::string resolveDataDir(const std::string& overrideDir = "");

    bool setDataDir(const std::string& dir);
    std::string dataDir() const { return dataDir_; }
    std::string tasksFile() const;
    std::string configFile() const;
    std::string resultFile() const;

    // 日期：默认取系统日期，可由配置文件或命令行覆盖以保证结果可复现
    Date today() const { return today_; }
    void setToday(const Date& d) { today_ = d; }

    // CRUD，返回操作是否成功，msg 给出说明
    bool add(const Task& t, std::string& msg);
    bool update(const Task& t, std::string& msg);
    bool remove(int id, std::string& msg);
    bool setDone(int id, bool done, std::string& msg);
    const Task* findById(int id) const;
    Task* findById(int id);

    const std::vector<Task>& all() const { return tasks_; }
    std::vector<const Task*> unfinished() const;
    std::vector<const Task*> overdue() const;       // 未完成且截止日期早于今天
    std::vector<const Task*> dueToday() const;      // 未完成且今天截止
    int nextId() const;
    void clear() { tasks_.clear(); }

    // 文件读写
    bool loadTasks(std::string& msg);
    bool saveTasks(std::string& msg) const;
    bool loadConfig(std::string& msg);
    bool saveConfig(std::string& msg) const;
    bool saveResult(const std::string& text, std::string& msg) const;
    std::string readResult() const;

    // 统计信息汇总
    struct Stats {
        int total = 0, done = 0, pending = 0, overdue = 0, dueToday = 0;
        double remainingHours = 0.0;
    };
    Stats stats() const;

private:
    std::vector<Task> tasks_;
    Date today_;
    std::string dataDir_;
};

#endif
