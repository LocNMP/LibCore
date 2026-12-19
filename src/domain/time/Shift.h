#ifndef DOMAIN_TIME_SHIFT_H
#define DOMAIN_TIME_SHIFT_H

// Phụ trách: TV5

#include "domain/time/DateTime.h"

#include <string>

// Value Object representing a librarian's daytime work shift [start, end).
// Invariant:
//   - tStart < tEnd (overnight shifts are not allowed)
class Shift
{
private:
    TimeOnly tStart;
    TimeOnly tEnd;

public:
    Shift(const TimeOnly& start, const TimeOnly& end);

    TimeOnly GetStart() const { return this->tStart; }
    TimeOnly GetEnd() const { return this->tEnd; }

    bool IsInShift(const TimeOnly& currentTime) const;
    std::string GetShiftInfo() const;

    bool operator==(const Shift& other) const;
    bool operator!=(const Shift& other) const;
};

#endif
