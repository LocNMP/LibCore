#ifndef DOMAIN_PEOPLE_STUDENT_H
#define DOMAIN_PEOPLE_STUDENT_H

// Phụ trách: TV4

#include "domain/people/Reader.h"

// Concrete Reader subclass representing a university student.
// Invariant:
//   - All Reader invariants hold with IDPrefix == "ST", MaxBorrowAmount == 5, MaxBorrowPeriod == 14
//   - sMajor is non-blank and contains no ';'
class Student : public Reader
{
private:
    std::string sMajor;

protected:
    std::string GetIDPrefix() const override;

public:
    Student(const std::string& id,
            const std::string& name,
            const std::string& phone,
            long long totalDebt,
            const std::string& major);

    std::string GetMajor() const { return this->sMajor; }
    int GetMaxBorrowPeriod() const override;
    int GetMaxBorrowAmount() const override;

    bool IsEligibleForThesis(const std::string& thesisMajor) const override;
    std::string ToCSV() const override;
    std::vector<std::pair<std::string, std::string>> GetDetails() const override;
};

#endif
