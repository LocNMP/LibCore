#ifndef DOMAIN_BOOKS_REFERENCEBOOK_H
#define DOMAIN_BOOKS_REFERENCEBOOK_H

// Phụ trách: TV2

#include "domain/books/Book.h"

// Concrete Book subclass representing a reference book (unique on-site vs borrowable).
// Invariant:
//   - All Book invariants hold with IDPrefix == "RB"
//   - sField is non-blank and contains no ';'
//   - eClassify is a valid RBClassify value
class ReferenceBook : public Book
{
private:
    std::string sField;
    RBClassify eClassify;

    std::string ClassifyMessage() const;

protected:
    std::string GetIDPrefix() const override;

public:
    ReferenceBook(const std::string& id,
                  const std::string& name,
                  const std::string& author,
                  const DateOnly& publishDate,
                  const DateOnly& today,
                  const std::string& location,
                  BookStatus status,
                  const std::string& field,
                  RBClassify classify);

    std::string GetField() const { return this->sField; }
    RBClassify GetClassify() const { return this->eClassify; }

    long long GetOverdateFined() const override;
    OperationResult CanBorrowBy(const Reader& reader) const override;
    std::string ToCSV() const override;
    std::vector<std::string> GetSearchKeys() const override;
    std::vector<std::pair<std::string, std::string>> GetDetails() const override;
};

#endif
