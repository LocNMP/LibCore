#ifndef TESTS_FAKES_FAKE_CLOCK_H
#define TESTS_FAKES_FAKE_CLOCK_H

// Phụ trách: TV5

#include "domain/ports/IClock.h"

// Hand-written FakeClock for deterministic unit testing of overdue fines and librarian shifts.
class FakeClock : public IClock
{
private:
    DateOnly currentDate;
    TimeOnly currentTime;

public:
    FakeClock(const DateOnly& date, const TimeOnly& time)
        : currentDate(date), currentTime(time)
    {
    }

    DateOnly Today() const override { return this->currentDate; }
    TimeOnly Now() const override { return this->currentTime; }

    void SetDate(const DateOnly& date) { this->currentDate = date; }
    void SetTime(const TimeOnly& time) { this->currentTime = time; }
    void AdvanceDays(int days) { this->currentDate = this->currentDate.AddDays(days); }
};

#endif
