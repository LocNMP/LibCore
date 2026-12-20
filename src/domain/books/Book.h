#ifndef DOMAIN_BOOKS_BOOK_H
#define DOMAIN_BOOKS_BOOK_H

// Phụ trách: TV3

#include "domain/common/IIdentifiable.h"
#include "domain/common/IToCSV.h"
#include "domain/common/OperationResult.h"
#include "domain/common/StatusEnums.h"
#include "domain/time/DateTime.h"

#include <string>
#include <utility>
#include <vector>

class Reader;

// Abstract Domain Entity representing a physical book copy in the university library.
// Invariant:
//   - sID matches "<IDPrefix><digits>" (non-empty numeric suffix, uppercase, no ';')
//   - sName, sAuthor, sLocation are non-blank and contain no ';'
//   - 1800 <= rPublishDate.GetYear() and rPublishDate <= today at creation
//   - eStatus is a valid BookStatus enum value
//   - No empty/invalid Book instance can ever be constructed (no default constructor)
class Book : public IToCSV, public IIdentifiable
{
private:
    std::string sID;
    std::string sName;
    std::string sAuthor;
    DateOnly rPublishDate;
    std::string sLocation;
    BookStatus eStatus;

protected:
    virtual std::string GetIDPrefix() const = 0;
    static std::string ValidateAndNormalizeID(const std::string& value, const std::string& prefix);
    static std::string ValidateNonEmptyNoSemicolon(const std::string& value, const std::string& emptyError);
    static DateOnly ValidatePublishDate(const DateOnly& value, const DateOnly& today);

    Book(const std::string& prefix,
         const std::string& id,
         const std::string& name,
         const std::string& author,
         const DateOnly& publishDate,
         const DateOnly& today,
         const std::string& location,
         BookStatus status);

public:
    virtual ~Book() = default;
    Book(const Book&) = delete;
    Book& operator=(const Book&) = delete;
    std::string GetID() const override { return this->sID; }
    std::string GetName() const { return this->sName; }
    std::string GetAuthor() const { return this->sAuthor; }
    DateOnly GetPublishDate() const { return this->rPublishDate; }
    std::string GetLocation() const { return this->sLocation; }
    BookStatus GetStatus() const { return this->eStatus; }
    std::string GetStatusMessage() const;

    virtual OperationResult CanBorrowBy(const Reader& reader) const;
    virtual long long GetOverdateFined() const = 0;

    bool SameAs(const Book* other) const;
    void UpdateLocation(const std::string& newLocation);
    void ChangeStatus(BookStatus newStatus);

    std::string ToCSV() const override;
    virtual std::vector<std::string> GetSearchKeys() const;
    virtual std::vector<std::pair<std::string, std::string>> GetDetails() const;
};

#endif
