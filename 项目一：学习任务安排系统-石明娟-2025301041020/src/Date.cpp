#include "Date.h"

#include <ctime>
#include <cstdio>
#include <sstream>
#include <iomanip>
#include <cctype>

Date::Date() : y_(1970), m_(1), d_(1) {}

Date::Date(int y, int m, int d) : y_(y), m_(m), d_(d) {}

bool Date::isValid(int y, int m, int d) {
    if (y < 1900 || y > 2200) return false;
    if (m < 1 || m > 12) return false;
    static const int mdays[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int lim = mdays[m];
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0))) lim = 29;
    return d >= 1 && d <= lim;
}

bool Date::isValid() const {
    return isValid(y_, m_, d_);
}

bool Date::parse(const std::string& s, Date& out) {
    // 严格接受 YYYY-MM-DD 或 YYYY/MM/DD，长度固定 10
    if (s.size() != 10) return false;
    if (s[4] != '-' && s[4] != '/') return false;
    if (s[7] != '-' && s[7] != '/') return false;
    for (int i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    int y = std::stoi(s.substr(0, 4));
    int m = std::stoi(s.substr(5, 2));
    int d = std::stoi(s.substr(8, 2));
    if (!isValid(y, m, d)) return false;
    out = Date(y, m, d);
    return true;
}

Date Date::today() {
    std::time_t t = std::time(nullptr);
    std::tm lt{};
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    return Date(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday);
}

std::string Date::toString() const {
    std::ostringstream os;
    os << std::setw(4) << std::setfill('0') << y_ << '-'
       << std::setw(2) << std::setfill('0') << m_ << '-'
       << std::setw(2) << std::setfill('0') << d_;
    return os.str();
}

long long Date::toDays() const {
    // 平移年份以便处理负年份，映射到 1970-01-01 为 0
    long long y = y_;
    long long m = m_;
    const long long a = (14 - m) / 12;
    y += a;
    m += 12 * a - 3;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned long long yoe = static_cast<unsigned long long>(y - era * 400);
    const unsigned long long doy = (153 * static_cast<unsigned long long>(m + 1) + 2) / 5
                                   + static_cast<unsigned long long>(d_) - 1;
    const unsigned long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long long>(doe) - 719468;
}

Date Date::fromDays(long long z) {
    z += 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned long long doe = static_cast<unsigned long long>(z - era * 146097);
    const unsigned long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = static_cast<long long>(yoe) + era * 400;
    const unsigned long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned long long mp = (5 * doy + 2) / 153;
    const unsigned long long d = doy - (153 * mp + 2) / 5 + 1;
    const unsigned long long m = mp + (mp < 10 ? 3 : -9);
    y += (m <= 2);
    return Date(static_cast<int>(y), static_cast<int>(m), static_cast<int>(d));
}

int Date::diffDays(const Date& other) const {
    return static_cast<int>(toDays() - other.toDays());
}

Date Date::addDays(int n) const {
    return fromDays(toDays() + n);
}

bool Date::operator<(const Date& o) const {
    if (y_ != o.y_) return y_ < o.y_;
    if (m_ != o.m_) return m_ < o.m_;
    return d_ < o.d_;
}
