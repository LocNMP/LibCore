#ifndef DOMAIN_TIME_DATETIME_H
#define DOMAIN_TIME_DATETIME_H

// Phụ trách: TV5

#include <string>

// Value Object representing a valid Gregorian calendar date (dd/MM/yyyy).
// Invariant:
//   - year >= 1
//   - 1 <= month <= 12
//   - 1 <= day <= DaysInMonth(year, month)
class DateOnly
{
private:
    int year;
    int month;
    int day;

    static bool IsLeapYear(int y);
    static int DaysInMonth(int y, int m);
    static int CivilToDays(int y, int m, int d);
    static DateOnly DaysToCivil(int z);

public:
    DateOnly(int y, int m, int d);

    int GetYear() const { return year; }
    int GetMonth() const { return month; }
    int GetDay() const { return day; }

    int DayNumber() const;
    DateOnly AddDays(int days) const;
    std::string ToString() const;

    static bool TryParseExact(const std::string& text, DateOnly& result);
    static DateOnly ParseExact(const std::string& text);

    bool operator==(const DateOnly& other) const;
    bool operator!=(const DateOnly& other) const;
    bool operator<(const DateOnly& other) const;
    bool operator<=(const DateOnly& other) const;
    bool operator>(const DateOnly& other) const;
    bool operator>=(const DateOnly& other) const;
};

// Value Object representing a valid 24-hour clock time (HH:mm).
// Invariant:
//   - 0 <= hour <= 23
//   - 0 <= minute <= 59
class TimeOnly
{
private:
    int hour;
    int minute;

public:
    TimeOnly(int h, int m);

    int GetHour() const { return hour; }
    int GetMinute() const { return minute; }

    std::string ToString() const;

    static bool TryParseExact(const std::string& text, TimeOnly& result);
    static TimeOnly Parse(const std::string& text);

    bool operator==(const TimeOnly& other) const;
    bool operator!=(const TimeOnly& other) const;
    bool operator<(const TimeOnly& other) const;
    bool operator<=(const TimeOnly& other) const;
    bool operator>(const TimeOnly& other) const;
    bool operator>=(const TimeOnly& other) const;
};

#endif
