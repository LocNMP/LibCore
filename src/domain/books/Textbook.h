#ifndef DOMAIN_BOOKS_TEXTBOOK_H
#define DOMAIN_BOOKS_TEXTBOOK_H

// Phụ trách: TV2

#include "domain/books/Book.h"

// Concrete Book subclass representing a university course textbook.
// Invariant:
//   - All Book invariants hold with IDPrefix == "TB"
//   - sSubject is non-blank and contains no ';'
class Textbook : public Book
{
private:
    std::string sSubject;

protected:
    std::string GetIDPrefix() const override;

public:
    Textbook(const std::string& id,
             const std::string& name,
             const std::string& author,
             const DateOnly& publishDate,
             const DateOnly& today,
             const std::string& location,
             BookStatus status,
             const std::string& subject);

    std::string GetSubject() const { return this->sSubject; }

    long long GetOverdateFined() const override;
    std::string ToCSV() const override;
    std::vector<std::string> GetSearchKeys() const override;
    std::vector<std::pair<std::string, std::string>> GetDetails() const override;
};

#endif
