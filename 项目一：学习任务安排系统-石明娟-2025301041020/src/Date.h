#ifndef DATE_H
#define DATE_H

#include <string>

// 简单日期类：仅处理公历年月日，支持合法性校验、日期差与格式化。
// 用于任务截止日期与“今天”之间的天数计算。
class Date {
public:
    Date();
    Date(int y, int m, int d);

    bool isValid() const;
    static bool isValid(int y, int m, int d);
    static bool parse(const std::string& s, Date& out);
    static Date today();

    std::string toString() const;   // YYYY-MM-DD
    int year() const { return y_; }
    int month() const { return m_; }
    int day() const { return d_; }

    // 返回 (*this) - other 的天数；若 this 晚于 other 则为正
    int diffDays(const Date& other) const;
    Date addDays(int n) const;

    bool operator==(const Date& o) const { return y_ == o.y_ && m_ == o.m_ && d_ == o.d_; }
    bool operator<(const Date& o) const;
    bool operator<=(const Date& o) const { return !(o < *this); }
    bool operator>(const Date& o) const { return o < *this; }
    bool operator>=(const Date& o) const { return !(*this < o); }

private:
    int y_, m_, d_;
    // 转为从 1970-01-01 起的天数（Howard Hinnant 算法，支持任意公历年份）
    long long toDays() const;
    static Date fromDays(long long z);
};

#endif
