// Phụ trách: TV5

#include "domain/people/Librarian.h"

Librarian::Librarian(const std::string& id,
                     const std::string& name,
                     const std::string& phone,
                     const Shift& workShift)
    : Person("LB", id, name, phone),
      shWorkShift(workShift)
{
}

bool Librarian::CheckOnDuty(const IClock& clock) const
{
    return this->shWorkShift.IsInShift(clock.Now());
}

std::string Librarian::ToCSV() const
{
    return Person::ToCSV() + ";" + this->shWorkShift.GetStart().ToString() + ";" + this->shWorkShift.GetEnd().ToString();
}

std::vector<std::pair<std::string, std::string>> Librarian::GetDetails() const
{
    auto details = Person::GetDetails();
    details.emplace_back("Ca trực", this->shWorkShift.GetShiftInfo());
    return details;
}

std::string Librarian::GetIDPrefix() const
{
    return "LB";
}
