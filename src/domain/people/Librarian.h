#ifndef DOMAIN_PEOPLE_LIBRARIAN_H
#define DOMAIN_PEOPLE_LIBRARIAN_H

// Phụ trách: TV4

#include "domain/people/Person.h"
#include "domain/ports/IClock.h"
#include "domain/time/Shift.h"

// Concrete Person subclass representing a library staff member with an assigned daytime Shift.
// Invariant:
//   - All Person invariants hold with IDPrefix == "LB"
//   - shWorkShift is always a valid Shift value object (held by value, never null)
class Librarian : public Person
{
private:
    Shift shWorkShift;

protected:
    std::string GetIDPrefix() const override;

public:
    Librarian(const std::string& id,
              const std::string& name,
              const std::string& phone,
              const Shift& workShift);

    const Shift& GetWorkShift() const { return this->shWorkShift; }

    bool CheckOnDuty(const IClock& clock) const;
    std::string ToCSV() const override;
    std::vector<std::pair<std::string, std::string>> GetDetails() const override;
};

#endif
