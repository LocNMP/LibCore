#ifndef DOMAIN_BOOKS_THESIS_H
#define DOMAIN_BOOKS_THESIS_H

// Phụ trách: TV3

#include "domain/books/Book.h"

// Concrete Book subclass representing an academic thesis.
// Invariant:
//   - All Book invariants hold with IDPrefix == "TH"
//   - sMajor, sAdvisor, sDegree are non-blank and contain no ';'
class Thesis : public Book
{
private:
    std::string sMajor;
    std::string sAdvisor;
    std::string sDegree;

protected:
    std::string GetIDPrefix() const override;

public:
    Thesis(const std::string& id,
           const std::string& name,
           const std::string& author,
           const DateOnly& publishDate,
           const DateOnly& today,
           const std::string& location,
           BookStatus status,
           const std::string& major,
           const std::string& advisor,
           const std::string& degree);

    std::string GetMajor() const { return this->sMajor; }
    std::string GetAdvisor() const { return this->sAdvisor; }
    std::string GetDegree() const { return this->sDegree; }

    long long GetOverdateFined() const override;
    OperationResult CanBorrowBy(const Reader& reader) const override;
    std::string ToCSV() const override;
    std::vector<std::string> GetSearchKeys() const override;
    std::vector<std::pair<std::string, std::string>> GetDetails() const override;
};

#endif
