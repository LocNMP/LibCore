#ifndef DOMAIN_PEOPLE_READER_H
#define DOMAIN_PEOPLE_READER_H

// Phụ trách: TV4

#include "domain/people/Person.h"

// Abstract Domain Entity representing a library borrower (Student or Lecturer).
// Invariant:
//   - All Person invariants hold
//   - 0 <= iCurrBorrowAmount <= GetMaxBorrowAmount()
//   - lTotalDebt >= 0
class Reader : public Person
{
private:
    int iCurrBorrowAmount = 0;
    long long lTotalDebt = 0;

protected:
    Reader(const std::string& prefix,
           const std::string& id,
           const std::string& name,
           const std::string& phoneNumber,
           long long totalDebt);

public:
    virtual ~Reader() = default;

    virtual int GetMaxBorrowPeriod() const = 0;
    virtual int GetMaxBorrowAmount() const = 0;

    int GetCurrBorrowAmount() const { return this->iCurrBorrowAmount; }
    long long GetTotalDebt() const { return this->lTotalDebt; }

    bool CanBorrow() const;
    void AddDebt(long long amount);
    void PayDebt(long long amount);
    void IncreaseBorrowAmount(int count);
    void DecreaseBorrowAmount(int count);

    virtual double GetFineDiscountRate() const;
    virtual bool IsEligibleForThesis(const std::string& thesisMajor) const;

    std::string ToCSV() const override;
    std::vector<std::pair<std::string, std::string>> GetDetails() const override;
};

#endif
