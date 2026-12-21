// Phụ trách: TV5

#include "domain/time/Shift.h"

#include <stdexcept>

Shift::Shift(const TimeOnly& start, const TimeOnly& end)
    : tStart(start), tEnd(end)
{
    if (start >= end)
    {
        throw std::invalid_argument("Ca trực không hợp lệ! Giờ bắt đầu phải nhỏ hơn giờ kết thúc (không hỗ trợ ca qua đêm)!");
    }
}

bool Shift::IsInShift(const TimeOnly& currentTime) const
{
    return (this->tStart <= currentTime && currentTime < this->tEnd);
}

std::string Shift::GetShiftInfo() const
{
    return this->tStart.ToString() + " - " + this->tEnd.ToString();
}

bool Shift::operator==(const Shift& other) const
{
    return this->tStart == other.tStart && this->tEnd == other.tEnd;
}

bool Shift::operator!=(const Shift& other) const
{
    return !(*this == other);
}
