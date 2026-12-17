#ifndef DOMAIN_PORTS_ICLOCK_H
#define DOMAIN_PORTS_ICLOCK_H

// Phụ trách: TV4

#include "domain/time/DateTime.h"

// External time dependency interface declared by Domain Core (Dependency Inversion).
// Implemented by SystemClock (Infrastructure) and FakeClock (tests).
class IClock
{
public:
    virtual DateOnly Today() const = 0;
    virtual TimeOnly Now() const = 0;
    virtual ~IClock() = default;
};

#endif
