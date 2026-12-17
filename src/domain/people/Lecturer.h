#ifndef DOMAIN_PEOPLE_LECTURER_H
#define DOMAIN_PEOPLE_LECTURER_H

// Phụ trách: TV3

#include "domain/people/Reader.h"

// Concrete Reader subclass representing a university lecturer.
// Invariant:
//   - All Reader invariants hold with IDPrefix == "LT", MaxBorrowAmount == 15, MaxBorrowPeriod == 45
//   - sFaculty is non-blank and contains no ';'
class Lecturer : public Reader
{
private:
    std::string sFaculty;

protected:
    std::string GetIDPrefix() const override;

public:
    Lecturer(const std::string& id,
             const std::string& name,
             const std::string& phone,
             long long totalDebt,
             const std::string& faculty);

    std::string GetFaculty() const { return this->sFaculty; }
    int GetMaxBorrowPeriod() const override;
    int GetMaxBorrowAmount() const override;

    double GetFineDiscountRate() const override;
    bool IsEligibleForThesis(const std::string& thesisMajor) const override;
    std::string ToCSV() const override;
    std::vector<std::pair<std::string, std::string>> GetDetails() const override;
};

#endif
