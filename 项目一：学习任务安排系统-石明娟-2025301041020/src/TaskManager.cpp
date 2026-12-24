#include "TaskManager.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif

namespace fs = std::filesystem;

// Windows 下把 UTF-8 字符串与 std::filesystem::path 互转，兼容中文目录名
static fs::path toPath(const std::string& utf8) {
#ifdef _WIN32
    if (utf8.empty()) return fs::path();
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    std::wstring w(n > 0 ? n - 1 : 0, L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &w[0], n);
    return fs::path(w);
#else
    return fs::path(utf8);
#endif
}

static std::string fromPath(const fs::path& p) {
#ifdef _WIN32
    std::wstring w = p.wstring();
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(n > 0 ? n - 1 : 0, '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr);
    return s;
#else
    return p.string();
#endif
}

static std::string joinPath(const std::string& a, const std::string& b) {
    return fromPath(toPath(a) / b);
}

TaskManager::TaskManager() : today_(Date::today()), dataDir_("data") {}

std::string TaskManager::resolveDataDir(const std::string& overrideDir) {
    if (!overrideDir.empty()) return overrideDir;
    std::vector<std::string> cands;
    cands.push_back("data");
    fs::path exe = fs::current_path();
#ifdef _WIN32
    // 通过模块路径获取可执行文件所在目录（宽字符 API，兼容中文路径）
    wchar_t buf[4096] = {0};
    DWORD n = GetModuleFileNameW(nullptr, buf, 4096);
    if (n > 0) exe = fs::path(std::wstring(buf, n)).parent_path();
#endif
    cands.push_back(joinPath(fromPath(exe), "data"));
    cands.push_back(joinPath(fromPath(exe.parent_path()), "data"));
    for (const auto& c : cands) {
        std::error_code ec;
        if (fs::is_directory(toPath(c), ec)) return c;
    }
    return "data";
}

bool TaskManager::setDataDir(const std::string& dir) {
    dataDir_ = dir.empty() ? "data" : dir;
    return true;
}

std::string TaskManager::tasksFile() const { return joinPath(dataDir_, "tasks.txt"); }
std::string TaskManager::configFile() const { return joinPath(dataDir_, "config.txt"); }
std::string TaskManager::resultFile() const { return joinPath(dataDir_, "schedule_result.txt"); }

const Task* TaskManager::findById(int id) const {
    for (const auto& t : tasks_) if (t.id == id) return &t;
    return nullptr;
}

Task* TaskManager::findById(int id) {
    for (auto& t : tasks_) if (t.id == id) return &t;
    return nullptr;
}

int TaskManager::nextId() const {
    int mx = 0;
    for (const auto& t : tasks_) mx = std::max(mx, t.id);
    return mx + 1;
}

bool TaskManager::add(const Task& t, std::string& msg) {
    std::string err;
    if (!Task::validate(t, err)) { msg = "新增失败：" + err; return false; }
    if (findById(t.id) != nullptr) {
        msg = "新增失败：编号 " + std::to_string(t.id) + " 已存在（不允许重复记录）";
        return false;
    }
    tasks_.push_back(t);
    msg = "已新增任务 #" + std::to_string(t.id) + " " + t.title;
    return true;
}

bool TaskManager::update(const Task& t, std::string& msg) {
    std::string err;
    if (!Task::validate(t, err)) { msg = "修改失败：" + err; return false; }
    Task* old = findById(t.id);
    if (!old) { msg = "修改失败：找不到编号 " + std::to_string(t.id) + " 的任务"; return false; }
    *old = t;
    msg = "已修改任务 #" + std::to_string(t.id) + " " + t.title;
    return true;
}

bool TaskManager::remove(int id, std::string& msg) {
    auto it = std::find_if(tasks_.begin(), tasks_.end(), [id](const Task& t) { return t.id == id; });
    if (it == tasks_.end()) { msg = "删除失败：找不到编号 " + std::to_string(id) + " 的任务"; return false; }
    std::string title = it->title;
    tasks_.erase(it);
    // 清理其它任务对该任务的前置依赖，避免出现悬空引用
    int cleaned = 0;
    for (auto& t : tasks_) {
        auto before = t.deps.size();
        t.deps.erase(std::remove(t.deps.begin(), t.deps.end(), id), t.deps.end());
        if (t.deps.size() != before) ++cleaned;
    }
    msg = "已删除任务 #" + std::to_string(id) + " " + title
          + (cleaned ? "（并清理了 " + std::to_string(cleaned) + " 条前置依赖）" : "");
    return true;
}

bool TaskManager::setDone(int id, bool done, std::string& msg) {
    Task* t = findById(id);
    if (!t) { msg = "操作失败：找不到编号 " + std::to_string(id) + " 的任务"; return false; }
    t->done = done;
    msg = std::string("任务 #") + std::to_string(id) + " " + t->title + " 已标记为"
          + (done ? "已完成" : "未完成");
    return true;
}

std::vector<const Task*> TaskManager::unfinished() const {
    std::vector<const Task*> v;
    for (const auto& t : tasks_) if (!t.done) v.push_back(&t);
    return v;
}

std::vector<const Task*> TaskManager::overdue() const {
    std::vector<const Task*> v;
    for (const auto& t : tasks_) if (!t.done && t.deadline < today_) v.push_back(&t);
    return v;
}

std::vector<const Task*> TaskManager::dueToday() const {
    std::vector<const Task*> v;
    for (const auto& t : tasks_) if (!t.done && t.deadline == today_) v.push_back(&t);
    return v;
}

TaskManager::Stats TaskManager::stats() const {
    Stats s;
    s.total = static_cast<int>(tasks_.size());
    for (const auto& t : tasks_) {
        if (t.done) { ++s.done; continue; }
        ++s.pending;
        s.remainingHours += t.hours;
        if (t.deadline < today_) ++s.overdue;
        else if (t.deadline == today_) ++s.dueToday;
    }
    return s;
}

bool TaskManager::loadTasks(std::string& msg) {
    std::ifstream in(toPath(tasksFile()), std::ios::in);
    if (!in) {
        msg = "数据文件不存在：" + tasksFile() + "（可先录入任务或加载示例数据）";
        return false;
    }
    std::vector<Task> loaded;
    std::string line;
    int lineNo = 0, skipped = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (line.empty() || line[0] == '#') continue;
        // 去除可能出现的 BOM 或 CR
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (lineNo == 1 && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line = line.substr(3);
        }
        Task t;
        std::string err;
        if (!Task::fromLine(line, t, err)) {
            msg = "第 " + std::to_string(lineNo) + " 行格式错误（" + err + "），已跳过该行";
            ++skipped;
            continue;
        }
        if (std::any_of(loaded.begin(), loaded.end(), [&](const Task& x) { return x.id == t.id; })) {
            msg = "第 " + std::to_string(lineNo) + " 行编号 " + std::to_string(t.id)
                  + " 重复，已跳过该行";
            ++skipped;
            continue;
        }
        loaded.push_back(t);
    }
    tasks_ = std::move(loaded);
    // 检查悬空依赖（仅提示，不静默修改数据）
    int dangling = 0;
    for (const auto& t : tasks_) {
        for (int d : t.deps) {
            if (findById(d) == nullptr) ++dangling;
        }
    }
    std::ostringstream os;
    os << "已从 " << tasksFile() << " 读取 " << tasks_.size() << " 条任务";
    if (skipped) os << "，跳过 " << skipped << " 条异常记录";
    if (dangling) os << "，警告：" << dangling << " 条前置依赖指向不存在的任务";
    msg = os.str();
    return true;
}

bool TaskManager::saveTasks(std::string& msg) const {
    std::error_code ec;
    fs::create_directories(toPath(dataDir_), ec);
    std::ofstream out(toPath(tasksFile()), std::ios::out | std::ios::trunc);
    if (!out) { msg = "保存失败：无法写入 " + tasksFile(); return false; }
    out << "# 字段: id|课程|任务名称|截止日期(YYYY-MM-DD)|预计用时(小时)|重要程度(1-5)|完成状态(0/1)|前置任务ID(分号分隔)\n";
    for (const auto& t : tasks_) out << t.toLine() << '\n';
    if (!out) { msg = "保存失败：写入过程出错"; return false; }
    msg = "已保存 " + std::to_string(tasks_.size()) + " 条任务到 " + tasksFile();
    return true;
}

bool TaskManager::loadConfig(std::string& msg) {
    std::ifstream in(toPath(configFile()), std::ios::in);
    if (!in) { msg = "配置文件不存在：" + configFile() + "，使用系统日期 " + today_.toString(); return false; }
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("today=", 0) == 0) {
            Date d;
            if (Date::parse(line.substr(6), d)) {
                today_ = d;
                msg = "已从配置读取演示日期：" + today_.toString();
                return true;
            }
            msg = "配置文件中的 today 日期不合法，使用系统日期 " + today_.toString();
            return false;
        }
    }
    msg = "配置文件中没有 today 项，使用系统日期 " + today_.toString();
    return false;
}

bool TaskManager::saveConfig(std::string& msg) const {
    std::error_code ec;
    fs::create_directories(toPath(dataDir_), ec);
    std::ofstream out(toPath(configFile()), std::ios::out | std::ios::trunc);
    if (!out) { msg = "保存配置失败：" + configFile(); return false; }
    out << "today=" << today_.toString() << "\n";
    msg = "已保存演示日期 " + today_.toString() + " 到 " + configFile();
    return true;
}

bool TaskManager::saveResult(const std::string& text, std::string& msg) const {
    std::error_code ec;
    fs::create_directories(toPath(dataDir_), ec);
    std::ofstream out(toPath(resultFile()), std::ios::out | std::ios::trunc);
    if (!out) { msg = "保存安排结果失败：" + resultFile(); return false; }
    out << text;
    msg = "已保存安排结果到 " + resultFile();
    return true;
}

std::string TaskManager::readResult() const {
    std::ifstream in(toPath(resultFile()), std::ios::in);
    if (!in) return "";
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}
