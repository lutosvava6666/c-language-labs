#include "ConsoleUI.h"
#include "Scheduler.h"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#ifdef _WIN32
#include <windows.h>
#endif

static std::string fmt2(double v) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(2) << v;
    return os.str();
}

static int displayWidth(const std::string& s) {
    int w = 0;
    for (size_t i = 0; i < s.size(); ) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        int len = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : (c >= 0xC0) ? 2 : 1;
        w += (len > 1 ? 2 : 1);
        i += len;
    }
    return w;
}

static std::string pad(const std::string& s, int width) {
    int w = displayWidth(s);
    return s + std::string(w < width ? width - w : 2, ' ');
}

bool ConsoleUI::readLine(const std::string& prompt, std::string& out) {
    while (true) {
        if (eof_) return false;
        std::cout << prompt;
        if (!std::getline(std::cin, out)) { eof_ = true; std::cout << "\n"; return false; }
        // 去掉 CR
        if (!out.empty() && out.back() == '\r') out.pop_back();
        return true;
    }
}

bool ConsoleUI::readInt(const std::string& prompt, int minV, int maxV, int& out) {
    std::string s;
    while (true) {
        if (!readLine(prompt, s)) return false;
        try {
            size_t pos = 0;
            int v = std::stoi(s, &pos);
            if (pos != s.size()) throw std::invalid_argument("tail");
            if (v < minV || v > maxV) {
                std::cout << "  输入超出范围（应为 " << minV << "~" << maxV << "），请重新输入。\n";
                continue;
            }
            out = v;
            return true;
        } catch (...) {
            std::cout << "  输入不是有效整数，请重新输入。\n";
        }
    }
}

bool ConsoleUI::readDouble(const std::string& prompt, double minV, double maxV, double& out) {
    std::string s;
    while (true) {
        if (!readLine(prompt, s)) return false;
        try {
            size_t pos = 0;
            double v = std::stod(s, &pos);
            if (pos != s.size()) throw std::invalid_argument("tail");
            if (v < minV || v > maxV) {
                std::cout << "  输入超出范围（应为 " << fmt2(minV) << "~" << fmt2(maxV)
                          << "），请重新输入。\n";
                continue;
            }
            out = v;
            return true;
        } catch (...) {
            std::cout << "  输入不是有效数字，请重新输入。\n";
        }
    }
}

bool ConsoleUI::readDate(const std::string& prompt, Date& out) {
    std::string s;
    while (true) {
        if (!readLine(prompt, s)) return false;
        if (Date::parse(s, out)) return true;
        std::cout << "  日期格式或日期无效，请输入 YYYY-MM-DD（如 2026-12-25）。\n";
    }
}

bool ConsoleUI::readYesNo(const std::string& prompt, bool& out) {
    std::string s;
    while (true) {
        if (!readLine(prompt, s)) return false;
        if (s == "y" || s == "Y" || s == "yes" || s == "YES" || s == "是") { out = true; return true; }
        if (s == "n" || s == "N" || s == "no" || s == "NO" || s == "否") { out = false; return true; }
        std::cout << "  请输入 y/n。\n";
    }
}

void ConsoleUI::printBanner() {
    std::cout << "\n==================================================\n";
    std::cout << "      学习任务安排系统  (项目一 / C++ 综合实验)\n";
    std::cout << "==================================================\n";
    auto s = mgr_.stats();
    std::cout << "演示日期: " << mgr_.today().toString()
              << " | 任务总数: " << s.total << " | 未完成: " << s.pending
              << " | 已逾期: " << s.overdue << " | 今日截止: " << s.dueToday << "\n";
    std::cout << "数据文件: " << mgr_.tasksFile() << "\n";
}

void ConsoleUI::printMainMenu() {
    std::cout << "\n---------------- 主菜单 ----------------\n";
    std::cout << " 1. 任务管理（录入 / 修改 / 删除 / 完成状态）\n";
    std::cout << " 2. 任务查询与统计\n";
    std::cout << " 3. 生成当天任务清单（优先级排程）\n";
    std::cout << " 4. 排程方案对比（优先级贪心 vs 0/1背包）\n";
    std::cout << " 5. 数据与设置（保存 / 加载 / 日期）\n";
    std::cout << " 0. 退出系统\n";
    std::cout << "----------------------------------------\n";
}

void ConsoleUI::printTaskTable(const std::vector<const Task*>& list) {
    if (list.empty()) {
        std::cout << "  （暂无符合条件的任务，数据为空）\n";
        return;
    }
    std::cout << pad("编号", 6) << pad("课程", 16) << pad("任务名称", 24)
              << pad("截止日期", 13) << pad("用时", 7) << pad("重要", 6)
              << pad("状态", 8) << "前置\n";
    std::cout << std::string(88, '-') << "\n";
    for (const Task* p : list) {
        const Task& t = *p;
        std::cout << pad(std::to_string(t.id), 6) << pad(t.course, 16) << pad(t.title, 24)
                  << pad(t.deadline.toString(), 13) << pad(fmt2(t.hours), 7)
                  << pad(std::to_string(t.importance), 6) << pad(t.statusText(), 8)
                  << t.depsText() << "\n";
    }
}

void ConsoleUI::printTaskDetail(const Task& t) {
    auto p = Scheduler::computePriority(t, mgr_.today());
    std::cout << "  编号: " << t.id << "  课程: " << t.course << "  任务: " << t.title << "\n";
    std::cout << "  截止: " << t.deadline.toString() << "（距今天 " << p.daysLeft
              << " 天，" << p.level << "）  预计用时: " << fmt2(t.hours) << " 小时\n";
    std::cout << "  重要程度: " << t.importance << "/5  完成状态: " << t.statusText()
              << "  前置任务: " << (t.depsText().empty() ? "无" : t.depsText()) << "\n";
    std::cout << "  优先级: P=" << fmt2(p.score) << " (U=" << fmt2(p.urgency)
              << ", I=" << fmt2(p.importance) << ")\n";
}

void ConsoleUI::printPriorityTable() {
    std::vector<const Task*> list = mgr_.unfinished();
    if (list.empty()) { std::cout << "  （没有未完成任务，无需排程）\n"; return; }
    std::vector<std::pair<double, const Task*>> rows;
    for (const Task* t : list)
        rows.push_back({Scheduler::computePriority(*t, mgr_.today()).score, t});
    std::sort(rows.begin(), rows.end(), [&](const auto& a, const auto& b) {
        auto pa = Scheduler::computePriority(*a.second, mgr_.today());
        auto pb = Scheduler::computePriority(*b.second, mgr_.today());
        if (std::fabs(a.first - b.first) > 1e-9) return a.first > b.first;
        if (pa.daysLeft != pb.daysLeft) return pa.daysLeft < pb.daysLeft;
        if (a.second->importance != b.second->importance)
            return a.second->importance > b.second->importance;
        return a.second->id < b.second->id;
    });
    std::cout << pad("编号", 6) << pad("课程", 16) << pad("任务名称", 24)
              << pad("距截止", 8) << pad("用时", 7) << pad("紧迫度U", 10)
              << pad("重要I", 8) << pad("优先级P", 10) << "等级\n";
    std::cout << std::string(96, '-') << "\n";
    for (const auto& r : rows) {
        auto p = Scheduler::computePriority(*r.second, mgr_.today());
        std::cout << pad(std::to_string(r.second->id), 6) << pad(r.second->course, 16)
                  << pad(r.second->title, 24) << pad(std::to_string(p.daysLeft), 8)
                  << pad(fmt2(r.second->hours), 7) << pad(fmt2(p.urgency), 10)
                  << pad(fmt2(p.importance), 8) << pad(fmt2(p.score), 10)
                  << p.level << "\n";
    }
}

bool ConsoleUI::inputDeps(int selfId, std::vector<int>& out) {
    std::string s;
    if (!readLine("前置任务编号（多个用 ; 分隔，无则直接回车）: ", s)) return false;
    out.clear();
    if (s.empty()) return true;
    std::istringstream is(s);
    std::string tok;
    while (std::getline(is, tok, ';')) {
        try {
            size_t pos = 0;
            int v = std::stoi(tok, &pos);
            if (pos != tok.size() || v <= 0 || v == selfId) throw std::invalid_argument("bad");
            out.push_back(v);
        } catch (...) {
            std::cout << "  前置编号格式无效（应为正整数且不能是自身），已忽略该项。\n";
        }
    }
    return true;
}

bool ConsoleUI::inputTask(int fixedId, Task& out) {
    out = Task();
    if (fixedId > 0) {
        out.id = fixedId;
    } else {
        std::cout << "  建议编号: " << mgr_.nextId() << "\n";
        if (!readInt("任务编号: ", 1, 1000000, out.id)) return false;
    }
    if (!readLine("所属课程: ", out.course)) return false;
    if (!readLine("任务名称: ", out.title)) return false;
    if (!readDate("截止日期 (YYYY-MM-DD): ", out.deadline)) return false;
    if (!readDouble("预计用时（小时，如 2 或 1.5）: ", 0.1, 100.0, out.hours)) return false;
    if (!readInt("重要程度（1~5，5 最高）: ", 1, 5, out.importance)) return false;
    bool doneQ;
    if (!readYesNo("是否已完成 (y/n): ", doneQ)) return false;
    out.done = doneQ;
    if (!inputDeps(out.id, out.deps)) return false;
    return true;
}

void ConsoleUI::menuTaskManage() {
    while (!eof_) {
        std::cout << "\n--- 任务管理 ---\n";
        std::cout << " 1. 录入任务   2. 修改任务   3. 删除任务   4. 切换完成状态   0. 返回\n";
        int op = 0;
        if (!readInt("请选择: ", 0, 4, op)) return;
        std::string msg;
        if (op == 0) return;
        if (op == 1) {
            Task t;
            if (!inputTask(0, t)) return;
            mgr_.add(t, msg);
            std::cout << "  " << msg << "\n";
        } else if (op == 2) {
            std::cout << "当前任务：\n";
            std::vector<const Task*> all;
            for (const auto& t : mgr_.all()) all.push_back(&t);
            printTaskTable(all);
            if (all.empty()) continue;
            int id;
            if (!readInt("输入要修改的任务编号: ", 1, 1000000, id)) return;
            const Task* old = mgr_.findById(id);
            if (!old) { std::cout << "  未找到编号 " << id << " 的任务。\n"; continue; }
            std::cout << "原任务详情：\n";
            printTaskDetail(*old);
            std::cout << "请输入新的信息（直接回车可保留原值）：\n";
            Task t = *old;
            std::string s;
            if (!readLine("所属课程 [" + old->course + "]: ", s)) return;
            if (!s.empty()) t.course = s;
            if (!readLine("任务名称 [" + old->title + "]: ", s)) return;
            if (!s.empty()) t.title = s;
            std::cout << "截止日期 [" << old->deadline.toString() << "]（回车保留）:\n";
            Date d;
            std::string ds;
            if (!readLine("> ", ds)) return;
            if (!ds.empty()) {
                if (Date::parse(ds, d)) t.deadline = d;
                else std::cout << "  日期无效，保留原截止日期。\n";
            }
            std::cout << "预计用时 [" << fmt2(old->hours) << "]（回车保留）:\n";
            std::string hs;
            if (!readLine("> ", hs)) return;
            if (!hs.empty()) {
                try {
                    double v = std::stod(hs);
                    if (v > 0 && v <= 100) t.hours = v;
                    else std::cout << "  用时超出范围，保留原值。\n";
                } catch (...) { std::cout << "  用时无效，保留原值。\n"; }
            }
            std::cout << "重要程度 [" << std::to_string(old->importance) << "]（回车保留，1~5）:\n";
            std::string is;
            if (!readLine("> ", is)) return;
            if (!is.empty()) {
                try {
                    int v = std::stoi(is);
                    if (v >= 1 && v <= 5) t.importance = v;
                } catch (...) { std::cout << "  重要程度无效，保留原值。\n"; }
            }
            std::cout << "前置任务 [" << (old->depsText().empty() ? "无" : old->depsText())
                      << "]（输入新列表覆盖，回车保留；输入 - 清空）:\n";
            std::string depStr;
            if (!readLine("> ", depStr)) return;
            if (depStr == "-") t.deps.clear();
            else if (!depStr.empty()) {
                t.deps.clear();
                std::istringstream iss(depStr);
                std::string tok;
                while (std::getline(iss, tok, ';')) {
                    try { t.deps.push_back(std::stoi(tok)); } catch (...) {}
                }
            }
            mgr_.update(t, msg);
            std::cout << "  " << msg << "\n";
        } else if (op == 3) {
            int id;
            if (!readInt("输入要删除的任务编号: ", 1, 1000000, id)) return;
            mgr_.remove(id, msg);
            std::cout << "  " << msg << "\n";
        } else if (op == 4) {
            int id;
            if (!readInt("输入任务编号: ", 1, 1000000, id)) return;
            const Task* t = mgr_.findById(id);
            if (!t) { std::cout << "  未找到编号 " << id << " 的任务。\n"; continue; }
            bool target = !t->done;
            mgr_.setDone(id, target, msg);
            std::cout << "  " << msg << "\n";
        }
    }
}

void ConsoleUI::menuQueryStats() {
    while (!eof_) {
        std::cout << "\n--- 任务查询与统计 ---\n";
        std::cout << " 1. 全部任务   2. 未完成任务   3. 已逾期任务   4. 今日截止\n";
        std::cout << " 5. 按课程筛选   6. 查看单条详情与优先级   7. 统计概览   0. 返回\n";
        int op = 0;
        if (!readInt("请选择: ", 0, 7, op)) return;
        if (op == 0) return;
        std::vector<const Task*> list;
        if (op == 1) for (const auto& t : mgr_.all()) list.push_back(&t);
        else if (op == 2) list = mgr_.unfinished();
        else if (op == 3) list = mgr_.overdue();
        else if (op == 4) list = mgr_.dueToday();
        else if (op == 5) {
            std::string course;
            if (!readLine("输入课程名称: ", course)) return;
            for (const auto& t : mgr_.all()) if (t.course == course) list.push_back(&t);
        } else if (op == 6) {
            int id;
            if (!readInt("输入任务编号: ", 1, 1000000, id)) return;
            const Task* t = mgr_.findById(id);
            if (!t) std::cout << "  未找到编号 " << id << " 的任务。\n";
            else printTaskDetail(*t);
            continue;
        } else if (op == 7) {
            auto s = mgr_.stats();
            std::cout << "  [统计概览] 演示日期 " << mgr_.today().toString() << "\n";
            std::cout << "  总任务: " << s.total << "  已完成: " << s.done
                      << "  未完成: " << s.pending << "\n";
            std::cout << "  已逾期: " << s.overdue << "  今日截止: " << s.dueToday
                      << "  未完成总预计用时: " << fmt2(s.remainingHours) << " 小时\n";
            std::map<std::string, int> byCourse;
            for (const auto& t : mgr_.all()) byCourse[t.course]++;
            std::cout << "  按课程分布:\n";
            for (const auto& kv : byCourse)
                std::cout << "    " << kv.first << ": " << kv.second << " 项\n";
            continue;
        }
        std::cout << "  共 " << list.size() << " 条记录：\n";
        printTaskTable(list);
    }
}

void ConsoleUI::menuSchedule() {
    if (mgr_.unfinished().empty()) {
        std::cout << "  当前没有未完成任务，无法生成清单。\n";
        return;
    }
    double avail = 0;
    if (!readDouble("请输入当天可用时间（小时）: ", 0.0, 2000.0, avail)) return;
    bool useDeps = false;
    if (!readYesNo("是否启用任务先后依赖约束 (y/n): ", useDeps)) return;

    std::cout << "\n优先级计算规则：\n  " << Scheduler::priorityFormula() << "\n\n";
    std::cout << "【未完成任务优先级明细】\n";
    printPriorityTable();

    ScheduleResult r = Scheduler::greedySchedule(mgr_.all(), mgr_.today(), avail, useDeps);
    std::cout << "\n" << r.toText();
    lastResultText_ = r.toText();
    std::string msg;
    mgr_.saveResult(lastResultText_, msg);
    std::cout << "  " << msg << "\n";
}

void ConsoleUI::menuCompare() {
    if (mgr_.unfinished().empty()) {
        std::cout << "  当前没有未完成任务，无法对比。\n";
        return;
    }
    double avail = 0;
    if (!readDouble("请输入当天可用时间（小时）: ", 0.0, 2000.0, avail)) return;
    bool useDeps = false;
    if (!readYesNo("是否启用任务先后依赖约束 (y/n): ", useDeps)) return;

    ScheduleResult g = Scheduler::greedySchedule(mgr_.all(), mgr_.today(), avail, useDeps);
    ScheduleResult k = Scheduler::knapsackSchedule(mgr_.all(), mgr_.today(), avail, useDeps);
    std::cout << "\n" << Scheduler::compareText(g, k);
    lastResultText_ = g.toText() + "\n" + k.toText() + "\n" + Scheduler::compareText(g, k);
    std::string msg;
    mgr_.saveResult(lastResultText_, msg);
    std::cout << "  " << msg << "\n";
}

void ConsoleUI::menuDataSettings() {
    while (!eof_) {
        std::cout << "\n--- 数据与设置 ---\n";
        std::cout << " 1. 保存任务到文件   2. 从文件加载任务   3. 设置演示日期（今天）\n";
        std::cout << " 4. 加载内置示例数据   5. 清空当前任务   6. 查看已保存的安排结果   0. 返回\n";
        int op = 0;
        if (!readInt("请选择: ", 0, 6, op)) return;
        std::string msg;
        if (op == 0) return;
        if (op == 1) { mgr_.saveTasks(msg); std::cout << "  " << msg << "\n"; }
        else if (op == 2) { mgr_.loadTasks(msg); std::cout << "  " << msg << "\n"; }
        else if (op == 3) {
            Date d;
            if (!readDate("输入新的演示日期 (YYYY-MM-DD): ", d)) return;
            mgr_.setToday(d);
            mgr_.saveConfig(msg);
            std::cout << "  " << msg << "\n";
        } else if (op == 4) {
            loadSampleData();
        } else if (op == 5) {
            bool yes;
            if (!readYesNo("确认清空内存中全部任务（未保存前不影响文件）(y/n): ", yes)) return;
            if (yes) { mgr_.clear(); std::cout << "  已清空内存中的任务。\n"; }
        } else if (op == 6) {
            std::string txt = mgr_.readResult();
            if (txt.empty()) std::cout << "  尚无已保存的安排结果文件。\n";
            else std::cout << txt;
        }
    }
}

void ConsoleUI::loadSampleData() {
    mgr_.clear();
    Date today = mgr_.today();
    struct Row { int id; const char* course; const char* title; int offset; double h; int imp; bool done; const char* deps; };
    std::vector<Row> rows = {
        {1, "高等数学", "第三章习题集", -2, 3.0, 5, false, ""},
        {2, "大学英语", "单元作文与词汇测验", 0, 1.5, 4, false, ""},
        {3, "程序设计", "综合实验报告初稿", 1, 4.0, 5, false, ""},
        {4, "线性代数", "矩阵章节复习", 3, 2.0, 3, false, ""},
        {5, "程序设计", "实验代码调试", 0, 2.5, 5, false, "3"},
        {6, "人工智能导论", "文献阅读笔记", 5, 3.0, 3, false, ""},
        {7, "高等数学", "期中错题整理", -1, 1.5, 4, false, ""},
        {8, "体育", "体测项目练习", 4, 1.0, 2, false, ""},
        {9, "大学英语", "听力训练", 2, 1.0, 2, false, ""},
        {10,"程序设计", "算法小测准备", 6, 2.0, 4, false, ""},
        {11,"思政课", "读书报告", 7, 2.5, 2, false, ""},
        {12,"线性代数", "特征值专题练习", 1, 2.0, 4, false, ""},
        {13,"高等数学", "极限与连续复习", 10, 3.5, 3, false, ""},
        {14,"人工智能导论", "课后编程题", 3, 3.0, 4, false, ""},
        {15,"程序设计", "课程项目答辩 PPT", 2, 1.5, 5, false, "3"},
        {16,"大学英语", "口语展示准备", 5, 1.0, 3, false, ""},
        {17,"高等数学", "课堂笔记补全", 0, 0.5, 3, true, ""},
        {18,"体育", "理论考试复习", 8, 1.0, 2, false, ""},
        {19,"线性代数", "行列式小测", -3, 1.0, 3, false, ""}
    };
    for (const auto& r : rows) {
        Task t;
        t.id = r.id;
        t.course = r.course;
        t.title = r.title;
        t.deadline = today.addDays(r.offset);
        t.hours = r.h;
        t.importance = r.imp;
        t.done = r.done;
        if (r.deps && *r.deps) {
            std::istringstream is(r.deps);
            std::string tok;
            while (std::getline(is, tok, ';')) t.deps.push_back(std::stoi(tok));
        }
        std::string err;
        Task::validate(t, err);
        mgr_.add(t, err);
    }
    std::cout << "  已加载 " << mgr_.all().size() << " 条示例任务（日期相对演示日期 "
              << today.toString() << " 生成）。\n";
}

void ConsoleUI::run(const AppOptions& opt) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    if (!opt.dataDir.empty()) mgr_.setDataDir(opt.dataDir);

    std::string msg;
    bool hasOverrideToday = false;
    if (!opt.todayOverride.empty()) {
        Date d;
        if (Date::parse(opt.todayOverride, d)) {
            mgr_.setToday(d);
            hasOverrideToday = true;
        } else {
            std::cout << "警告：--today 日期无效，忽略该参数。\n";
        }
    }
    if (!hasOverrideToday) mgr_.loadConfig(msg);

    bool loaded = mgr_.loadTasks(msg);
    std::cout << "启动加载: " << msg << "\n";
    if (!loaded) {
        if (opt.loadSampleIfMissing) {
            loadSampleData();
            mgr_.saveTasks(msg);
            std::cout << "  " << msg << "\n";
        } else {
            std::cout << "当前任务为空，可在菜单 1 录入，或在菜单 5 加载示例数据。\n";
        }
    }

    while (!eof_) {
        printBanner();
        printMainMenu();
        int op = 0;
        if (!readInt("请选择操作: ", 0, 5, op)) break;
        if (op == 0) {
            bool save = false;
            if (readYesNo("退出前是否保存任务到文件 (y/n): ", save)) {
                if (save) { mgr_.saveTasks(msg); std::cout << "  " << msg << "\n"; }
            }
            std::cout << "已退出系统。\n";
            break;
        }
        if (op == 1) menuTaskManage();
        else if (op == 2) menuQueryStats();
        else if (op == 3) menuSchedule();
        else if (op == 4) menuCompare();
        else if (op == 5) menuDataSettings();
    }
}
