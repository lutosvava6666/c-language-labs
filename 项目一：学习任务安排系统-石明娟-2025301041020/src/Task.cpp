#include "Task.h"

#include <sstream>
#include <cctype>
#include <algorithm>

static std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::string Task::depsText() const {
    std::ostringstream os;
    for (size_t i = 0; i < deps.size(); ++i) {
        if (i) os << ';';
        os << deps[i];
    }
    return os.str();
}

std::string Task::toLine() const {
    std::ostringstream os;
    os << id << '|' << course << '|' << title << '|' << deadline.toString() << '|'
       << hours << '|' << importance << '|' << (done ? 1 : 0) << '|' << depsText();
    return os.str();
}

bool Task::validate(const Task& t, std::string& err) {
    if (t.id <= 0) { err = "任务编号必须为正整数"; return false; }
    if (t.course.empty() || t.title.empty()) { err = "课程与任务名称不能为空"; return false; }
    if (t.course.find('|') != std::string::npos || t.title.find('|') != std::string::npos) {
        err = "课程与任务名称不能包含分隔符 '|'"; return false;
    }
    if (!t.deadline.isValid()) { err = "截止日期不合法"; return false; }
    if (t.hours <= 0.0 || t.hours > 100.0) { err = "预计用时必须在 (0, 100] 小时内"; return false; }
    if (t.importance < 1 || t.importance > 5) { err = "重要程度必须为 1~5 的整数"; return false; }
    // 依赖不能包含自身或重复 ID
    for (size_t i = 0; i < t.deps.size(); ++i) {
        if (t.deps[i] <= 0) { err = "前置任务编号必须为正整数"; return false; }
        if (t.deps[i] == t.id) { err = "任务不能依赖自身"; return false; }
        for (size_t j = 0; j < i; ++j) {
            if (t.deps[i] == t.deps[j]) { err = "前置任务列表存在重复编号"; return false; }
        }
    }
    return true;
}

bool Task::fromLine(const std::string& line, Task& out, std::string& err) {
    // 手工按 '|' 切分，保留行尾空字段（std::getline 在末尾分隔符后不会产出空串）
    std::vector<std::string> f;
    size_t start = 0;
    while (true) {
        size_t pos = line.find('|', start);
        if (pos == std::string::npos) {
            f.push_back(trim(line.substr(start)));
            break;
        }
        f.push_back(trim(line.substr(start, pos - start)));
        start = pos + 1;
    }
    if (f.size() != 8) {
        err = "字段数应为 8（实际 " + std::to_string(f.size()) + "）";
        return false;
    }
    try {
        size_t pos = 0;
        out.id = std::stoi(f[0], &pos);
        if (pos != f[0].size()) { err = "任务编号不是整数"; return false; }
    } catch (...) { err = "任务编号不是整数"; return false; }

    out.course = f[1];
    out.title = f[2];
    if (!Date::parse(f[3], out.deadline)) { err = "截止日期格式应为 YYYY-MM-DD"; return false; }

    try {
        size_t pos = 0;
        out.hours = std::stod(f[4], &pos);
        if (pos != f[4].size()) { err = "预计用时不是数字"; return false; }
    } catch (...) { err = "预计用时不是数字"; return false; }

    try {
        size_t pos = 0;
        out.importance = std::stoi(f[5], &pos);
        if (pos != f[5].size()) { err = "重要程度不是整数"; return false; }
    } catch (...) { err = "重要程度不是整数"; return false; }

    if (f[6] != "0" && f[6] != "1") { err = "完成状态必须为 0 或 1"; return false; }
    out.done = (f[6] == "1");

    out.deps.clear();
    if (!f[7].empty()) {
        std::istringstream ds(f[7]);
        std::string tok;
        while (std::getline(ds, tok, ';')) {
            tok = trim(tok);
            if (tok.empty()) continue;
            try {
                size_t pos = 0;
                int v = std::stoi(tok, &pos);
                if (pos != tok.size()) { err = "前置任务编号含非法字符"; return false; }
                out.deps.push_back(v);
            } catch (...) { err = "前置任务编号不是整数"; return false; }
        }
    }
    return validate(out, err);
}
