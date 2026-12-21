// Phụ trách: TV5

#include "infrastructure/SystemClock.h"

#include <ctime>

DateOnly SystemClock::Today() const
{
    std::time_t now = std::time(nullptr);
    std::tm* localTm = std::localtime(&now);
    return DateOnly(localTm->tm_year + 1900, localTm->tm_mon + 1, localTm->tm_mday);
}

TimeOnly SystemClock::Now() const
{
    std::time_t now = std::time(nullptr);
    std::tm* localTm = std::localtime(&now);
    return TimeOnly(localTm->tm_hour, localTm->tm_min);
}
