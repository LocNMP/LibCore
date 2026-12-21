// Phụ trách: TV5

#include "domain/time/DateTime.h"
#include "domain/common/DomainUtils.h"

#include <cctype>
#include <iomanip>
#include <sstream>
#include <stdexcept>

bool DateOnly::IsLeapYear(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

int DateOnly::DaysInMonth(int y, int m)
{
    static const int days[] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m < 1 || m > 12) return 0;
    if (m == 2 && IsLeapYear(y)) return 29;
    return days[m];
}

int DateOnly::CivilToDays(int y, int m, int d)
{
    y -= (m <= 2) ? 1 : 0;
    int era = (y >= 0 ? y : y - 399) / 400;
    int yoe = y - era * 400;
    int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

DateOnly DateOnly::DaysToCivil(int z)
{
    z += 719468;
    int era = (z >= 0 ? z : z - 146096) / 146097;
    int doe = z - era * 146097;
    int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int y = yoe + era * 400;
    int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int mp = (5 * doy + 2) / 153;
    int d = doy - (153 * mp + 2) / 5 + 1;
    int m = mp + (mp < 10 ? 3 : -9);
    y += (m <= 2) ? 1 : 0;
    return DateOnly(y, m, d);
}

DateOnly::DateOnly(int y, int m, int d) : year(y), month(m), day(d)
{
    if (y < 1 || m < 1 || m > 12 || d < 1 || d > DaysInMonth(y, m))
    {
        throw std::invalid_argument("Ngày tháng năm không hợp lệ!");
    }
}

int DateOnly::DayNumber() const
{
    return CivilToDays(year, month, day);
}

DateOnly DateOnly::AddDays(int days) const
{
    return DaysToCivil(DayNumber() + days);
}

std::string DateOnly::ToString() const
{
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << day << "/"
        << std::setw(2) << month << "/"
        << std::setw(4) << year;
    return oss.str();
}

bool DateOnly::TryParseExact(const std::string& text, DateOnly& result)
{
    if (text.size() != 10) return false;
    if (text[2] != '/' || text[5] != '/') return false;

    for (size_t i = 0; i < text.size(); i++)
    {
        if (i == 2 || i == 5) continue;
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) return false;
    }

    int d = std::stoi(text.substr(0, 2));
    int m = std::stoi(text.substr(3, 2));
    int y = std::stoi(text.substr(6, 4));

    if (y < 1 || m < 1 || m > 12 || d < 1 || d > DaysInMonth(y, m))
    {
        return false;
    }

    result = DateOnly(y, m, d);
    return true;
}

DateOnly DateOnly::ParseExact(const std::string& text)
{
    DateOnly date(2000, 1, 1);
    if (!TryParseExact(text, date))
    {
        throw std::invalid_argument("Định dạng ngày phải là dd/MM/yyyy!");
    }
    return date;
}

bool DateOnly::operator==(const DateOnly& other) const
{
    return year == other.year && month == other.month && day == other.day;
}

bool DateOnly::operator!=(const DateOnly& other) const { return !(*this == other); }

bool DateOnly::operator<(const DateOnly& other) const
{
    if (year != other.year) return year < other.year;
    if (month != other.month) return month < other.month;
    return day < other.day;
}

bool DateOnly::operator<=(const DateOnly& other) const { return *this < other || *this == other; }
bool DateOnly::operator>(const DateOnly& other) const { return other < *this; }
bool DateOnly::operator>=(const DateOnly& other) const { return other <= *this; }

TimeOnly::TimeOnly(int h, int m) : hour(h), minute(m)
{
    if (h < 0 || h > 23 || m < 0 || m > 59)
    {
        throw std::invalid_argument("Giờ phút không hợp lệ!");
    }
}

std::string TimeOnly::ToString() const
{
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << hour << ":"
        << std::setw(2) << minute;
    return oss.str();
}

bool TimeOnly::TryParseExact(const std::string& text, TimeOnly& result)
{
    if (text.size() != 5 || text[2] != ':') return false;
    for (size_t i = 0; i < text.size(); i++)
    {
        if (i == 2) continue;
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) return false;
    }

    int h = std::stoi(text.substr(0, 2));
    int m = std::stoi(text.substr(3, 2));

    if (h < 0 || h > 23 || m < 0 || m > 59) return false;

    result = TimeOnly(h, m);
    return true;
}

TimeOnly TimeOnly::Parse(const std::string& text)
{
    std::string trimmed = DomainUtils::Trim(text);
    TimeOnly t(0, 0);
    if (TryParseExact(trimmed, t))
    {
        return t;
    }

    size_t colon = trimmed.find(':');
    if (colon != std::string::npos)
    {
        int h = 0, m = 0;
        if (DomainUtils::TryParseInt(trimmed.substr(0, colon), h) &&
            DomainUtils::TryParseInt(trimmed.substr(colon + 1), m) &&
            h >= 0 && h <= 23 && m >= 0 && m <= 59)
        {
            return TimeOnly(h, m);
        }
    }

    throw std::invalid_argument("Định dạng giờ phải là HH:mm!");
}

bool TimeOnly::operator==(const TimeOnly& other) const { return hour == other.hour && minute == other.minute; }
bool TimeOnly::operator!=(const TimeOnly& other) const { return !(*this == other); }

bool TimeOnly::operator<(const TimeOnly& other) const
{
    if (hour != other.hour) return hour < other.hour;
    return minute < other.minute;
}

bool TimeOnly::operator<=(const TimeOnly& other) const { return *this < other || *this == other; }
bool TimeOnly::operator>(const TimeOnly& other) const { return other < *this; }
bool TimeOnly::operator>=(const TimeOnly& other) const { return other <= *this; }
