#include "Scheduler.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <map>
#include <set>

static std::string fmt(double v, int prec = 2) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(prec) << v;
    return os.str();
}

// 中文字符按 2 列计算显示宽度，保证表格对齐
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

std::string Scheduler::priorityFormula() {
    return "P = 0.65 * U + 0.35 * I；"
           "U = 逾期时 120 + min(30, 3*逾期天数)，否则 100 / (1 + 距截止天数)；"
           "I = 重要程度 * 10（1~5 分）。同分时依次比较：截止日期更早、重要程度更高、编号更小。";
}

PriorityInfo Scheduler::computePriority(const Task& t, const Date& today) {
    PriorityInfo p;
    p.taskId = t.id;
    p.daysLeft = t.deadline.diffDays(today);
    p.importance = t.importance * 10.0;
    if (p.daysLeft < 0) {
        p.urgency = 120.0 + std::min(30.0, 3.0 * (-p.daysLeft));
        p.level = "已逾期";
    } else {
        p.urgency = 100.0 / (1.0 + p.daysLeft);
        if (p.daysLeft == 0) p.level = "今日截止";
        else if (p.daysLeft <= 2) p.level = "临近截止";
        else if (p.daysLeft <= 6) p.level = "较近截止";
        else p.level = "常规安排";
    }
    p.score = 0.65 * p.urgency + 0.35 * p.importance;
    return p;
}

static bool priorityGreater(const PriorityInfo& a, const PriorityInfo& b,
                            const std::map<int, Task>& index) {
    if (std::fabs(a.score - b.score) > 1e-9) return a.score > b.score;
    if (a.daysLeft != b.daysLeft) return a.daysLeft < b.daysLeft;
    int ia = index.count(a.taskId) ? index.at(a.taskId).importance : 0;
    int ib = index.count(b.taskId) ? index.at(b.taskId).importance : 0;
    if (ia != ib) return ia > ib;
    return a.taskId < b.taskId;
}

bool Scheduler::checkDependencies(const std::vector<Task>& allTasks,
                                  const std::vector<int>& chosenIds, std::string& detail) {
    std::map<int, const Task*> byId;
    for (const auto& t : allTasks) byId[t.id] = &t;
    std::set<int> chosen(chosenIds.begin(), chosenIds.end());
    std::ostringstream os;
    int bad = 0;
    for (int id : chosenIds) {
        const Task* t = byId[id];
        if (!t) continue;
        for (int d : t->deps) {
            const Task* dep = byId.count(d) ? byId[d] : nullptr;
            if (!dep) {
                os << "任务 #" << id << " 的前置 #" << d << " 不存在；";
                ++bad;
            } else if (!dep->done && !chosen.count(d)) {
                os << "任务 #" << id << " 的前置 #" << d << " 未完成且未排入；";
                ++bad;
            }
        }
    }
    detail = os.str();
    return bad == 0;
}

ScheduleResult Scheduler::greedySchedule(const std::vector<Task>& tasks, const Date& today,
                                         double availableHours, bool useDependencies) {
    ScheduleResult res;
    res.today = today;
    res.availableHours = availableHours;
    res.method = "优先级贪心";

    std::map<int, Task> byId;
    std::vector<PriorityInfo> infos;
    for (const auto& t : tasks) {
        byId[t.id] = t;
        if (!t.done) infos.push_back(computePriority(t, today));
    }
    std::sort(infos.begin(), infos.end(), [&](const PriorityInfo& a, const PriorityInfo& b) {
        return priorityGreater(a, b, byId);
    });

    double left = availableHours;
    std::set<int> scheduledIds;
    for (const auto& p : infos) {
        const Task& t = byId[p.taskId];
        // 1) 先检查先后依赖
        if (useDependencies) {
            std::string why;
            bool ok = true;
            for (int d : t.deps) {
                auto it = byId.find(d);
                if (it == byId.end()) {
                    why = "前置任务 #" + std::to_string(d) + " 不存在";
                    ok = false;
                    break;
                }
                if (!it->second.done && !scheduledIds.count(d)) {
                    why = "前置任务 #" + std::to_string(d) + " " + it->second.title
                          + " 尚未完成或未能排入";
                    ok = false;
                    break;
                }
            }
            if (!ok) {
                res.unscheduled.push_back({t.id, t.course, t.title, t.hours, p.score, why});
                continue;
            }
        }
        // 2) 再检查当日可用时间
        if (t.hours > left + 1e-9) {
            std::string why;
            if (t.hours > availableHours + 1e-9) {
                why = "单项任务过长：需 " + fmt(t.hours) + " 小时，超过当天可用 "
                      + fmt(availableHours) + " 小时";
            } else {
                why = "剩余时间不足：需 " + fmt(t.hours) + " 小时，仅剩 " + fmt(left) + " 小时";
            }
            res.unscheduled.push_back({t.id, t.course, t.title, t.hours, p.score, why});
            continue;
        }
        // 3) 安排该任务
        std::ostringstream reason;
        reason << p.level << "（距截止 " << p.daysLeft << " 天, U=" << fmt(p.urgency)
               << "）+ 重要度" << t.importance << "（I=" << fmt(p.importance)
               << "）→ P=" << fmt(p.score);
        res.scheduled.push_back({t.id, t.course, t.title, t.deadline, t.hours,
                                 t.importance, p.score, reason.str()});
        scheduledIds.insert(t.id);
        left -= t.hours;
        res.usedHours += t.hours;
    }
    std::vector<int> chosen;
    for (const auto& s : res.scheduled) chosen.push_back(s.taskId);
    res.dependencyViolations = checkDependencies(tasks, chosen, res.violationDetail)
                               ? 0 : static_cast<int>(std::count(res.violationDetail.begin(),
                                                                 res.violationDetail.end(), ';'));
    return res;
}

ScheduleResult Scheduler::knapsackSchedule(const std::vector<Task>& tasks, const Date& today,
                                           double availableHours, bool useDependencies) {
    ScheduleResult res;
    res.today = today;
    res.availableHours = availableHours;
    res.method = "0/1背包（对照）";

    // 以 0.5 小时为 1 个容量单位，向上取整保证不会超出可用时间
    constexpr int SCALE = 2;
    constexpr int MAX_CAP = 4000;   // 最大 2000 小时，防止内存过大
    int cap = std::min(MAX_CAP, static_cast<int>(std::floor(availableHours * SCALE + 1e-9)));
    std::vector<Task> cands;
    std::vector<PriorityInfo> infos;
    for (const auto& t : tasks) {
        if (!t.done) {
            cands.push_back(t);
            infos.push_back(computePriority(t, today));
        }
    }
    int n = static_cast<int>(cands.size());
    std::vector<int> w(n), v(n);
    for (int i = 0; i < n; ++i) {
        w[i] = static_cast<int>(std::ceil(cands[i].hours * SCALE - 1e-9));
        v[i] = static_cast<int>(std::llround(infos[i].score * 100.0));
    }

    // 二维 0/1 背包 DP：dp[i][c] 为前 i 个任务在容量 c 内的最大优先级总分
    std::vector<std::vector<int>> dp(n + 1, std::vector<int>(cap + 1, 0));
    std::vector<std::vector<unsigned char>> take(n + 1, std::vector<unsigned char>(cap + 1, 0));
    for (int i = 1; i <= n; ++i) {
        for (int c = 0; c <= cap; ++c) {
            dp[i][c] = dp[i - 1][c];
            if (w[i - 1] <= c && dp[i - 1][c - w[i - 1]] + v[i - 1] > dp[i][c]) {
                dp[i][c] = dp[i - 1][c - w[i - 1]] + v[i - 1];
                take[i][c] = 1;
            }
        }
    }
    std::vector<int> chosen;
    int c = cap;
    for (int i = n; i >= 1; --i) {
        if (take[i][c]) {
            chosen.push_back(i - 1);
            c -= w[i - 1];
        }
    }
    std::reverse(chosen.begin(), chosen.end());

    // 若启用依赖约束：反复剔除前置未满足的选中任务，直到稳定
    int removed = 0;
    if (useDependencies) {
        std::vector<int> chosenIds;
        for (int idx : chosen) chosenIds.push_back(cands[idx].id);
        bool changed = true;
        while (changed) {
            changed = false;
            std::vector<int> next;
            for (int idx : chosen) {
                const Task& t = cands[idx];
                bool ok = true;
                for (int d : t.deps) {
                    bool satisfied = false;
                    for (int id : chosenIds) if (id == d) satisfied = true;
                    for (const auto& all : tasks) if (all.id == d && all.done) satisfied = true;
                    if (!satisfied) { ok = false; break; }
                }
                if (ok) next.push_back(idx);
                else { ++removed; changed = true; }
            }
            chosen = next;
            chosenIds.clear();
            for (int idx : chosen) chosenIds.push_back(cands[idx].id);
        }
    }

    // 按优先级降序展示（与贪心保持一致的阅读顺序）
    std::map<int, Task> byId;
    for (const auto& t : cands) byId[t.id] = t;
    std::sort(chosen.begin(), chosen.end(), [&](int a, int b) {
        return priorityGreater(infos[a], infos[b], byId);
    });
    std::set<int> chosenSet;
    for (int idx : chosen) {
        const Task& t = cands[idx];
        chosenSet.insert(t.id);
        res.scheduled.push_back({t.id, t.course, t.title, t.deadline, t.hours,
                                 t.importance, infos[idx].score,
                                 "背包选择：优先级 " + fmt(infos[idx].score) + "，耗时 "
                                 + fmt(t.hours) + " 小时"});
        res.usedHours += t.hours;
    }
    for (size_t i = 0; i < cands.size(); ++i) {
        if (!chosenSet.count(cands[i].id)) {
            std::string why = useDependencies
                ? "未在最优价值组合中（可能为满足依赖或总价值更高）"
                : "未在总优先级价值最优的组合中";
            res.unscheduled.push_back({cands[i].id, cands[i].course, cands[i].title,
                                       cands[i].hours, infos[i].score, why});
        }
    }
    std::vector<int> chosenIds;
    for (int idx : chosen) chosenIds.push_back(cands[idx].id);
    if (!checkDependencies(tasks, chosenIds, res.violationDetail)) {
        res.dependencyViolations = static_cast<int>(
            std::count(res.violationDetail.begin(), res.violationDetail.end(), ';'));
    }
    if (removed > 0) {
        res.violationDetail += "（依赖修复剔除 " + std::to_string(removed) + " 项）";
    }
    return res;
}

double ScheduleResult::totalPriority() const {
    double s = 0.0;
    for (const auto& x : scheduled) s += x.priority;
    return s;
}

std::string ScheduleResult::toText() const {
    std::ostringstream os;
    os << "========== 学习任务安排清单 ==========\n";
    os << "演示日期: " << today.toString() << "\n";
    os << "排程方法: " << method << "\n";
    os << "当天可用时间: " << fmt(availableHours) << " 小时\n";
    os << "已安排用时: " << fmt(usedHours) << " 小时（利用率 " << fmt(utilization()) << "%）\n";
    os << "已安排任务数: " << scheduled.size() << "，未安排任务数: " << unscheduled.size() << "\n";
    os << "依赖冲突数: " << dependencyViolations << "\n";
    os << "--------------------------------------\n";
    os << "【已安排任务】\n";
    if (scheduled.empty()) os << "  （无）\n";
    int order = 1;
    for (const auto& s : scheduled) {
        os << " " << order++ << ". #" << s.taskId << " [" << s.course << "] " << s.title
           << " | 截止 " << s.deadline.toString() << " | " << fmt(s.hours) << "h"
           << " | 重要度 " << s.importance << " | 优先级 " << fmt(s.priority) << "\n";
        os << "    理由: " << s.reason << "\n";
    }
    os << "【未安排任务及原因】\n";
    if (unscheduled.empty()) os << "  （无）\n";
    for (const auto& u : unscheduled) {
        os << " - #" << u.taskId << " [" << u.course << "] " << u.title
           << " | " << fmt(u.hours) << "h | 优先级 " << fmt(u.priority)
           << " | 原因: " << u.reason << "\n";
    }
    os << "======================================\n";
    return os.str();
}

std::string Scheduler::compareText(const ScheduleResult& g, const ScheduleResult& k) {
    std::ostringstream os;
    os << "================ 排程方案对比 ================\n";
    os << pad("指标", 22) << pad("优先级贪心", 22) << "0/1背包\n";
    os << std::string(60, '-') << "\n";
    os << pad("是否超出时间限制", 22)
       << pad(g.usedHours <= g.availableHours + 1e-9 ? "否（满足）" : "是（违规）", 22)
       << (k.usedHours <= k.availableHours + 1e-9 ? "否（满足）" : "是（违规）") << "\n";
    os << pad("依赖冲突数", 22) << pad(std::to_string(g.dependencyViolations), 22)
       << k.dependencyViolations << "\n";
    os << pad("完成任务数", 22) << pad(std::to_string(g.completedCount()), 22)
       << k.completedCount() << "\n";
    os << pad("已安排总时长(h)", 22) << pad(fmt(g.usedHours), 22) << fmt(k.usedHours) << "\n";
    os << pad("时间利用率(%)", 22) << pad(fmt(g.utilization()), 22) << fmt(k.utilization()) << "\n";
    os << pad("总优先级得分", 22) << pad(fmt(g.totalPriority()), 22) << fmt(k.totalPriority()) << "\n";
    os << "--------------------------------------------\n";
    os << "优先级贪心：优先保证紧急/重要任务尽早被安排，可能占用较多时间；\n";
    os << "0/1背包：在总时长约束下最大化“优先级总分”，可能放弃部分低分长任务、留出空闲。\n";
    os << "============================================\n";
    return os.str();
}
