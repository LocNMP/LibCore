#ifndef INFRASTRUCTURE_SYSTEM_CLOCK_H
#define INFRASTRUCTURE_SYSTEM_CLOCK_H

// Phụ trách: TV5

#include "domain/ports/IClock.h"

// Production clock implementation using the host operating system clock.
class SystemClock : public IClock
{
public:
    DateOnly Today() const override;
    TimeOnly Now() const override;
};

#endif
