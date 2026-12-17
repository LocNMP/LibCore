#ifndef DOMAIN_BORROWING_BORROWINGSLIP_H
#define DOMAIN_BORROWING_BORROWINGSLIP_H

// Phụ trách: TV1

#include "domain/common/IIdentifiable.h"
#include "domain/common/IToCSV.h"
#include "domain/common/OperationResult.h"
#include "domain/common/StatusEnums.h"
#include "domain/ports/IClock.h"
#include "domain/time/DateTime.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

class Book;
class Reader;
class Librarian;
class Library;

// Domain Entity representing a borrowing transaction lifecycle (5-state machine).
// Invariant:
//   - rBorrower is always non-null (observes a Reader owned by Library)
//   - sID is "[DRAFT]" while Draft, or "SLIP<digits>" once assigned (immutable afterwards)
//   - eStatus strictly follows valid transitions:
//       Draft -> WaitingForPickup -> Borrowing -> Returned
//       WaitingForPickup -> Cancelled
//   - lTotalFine >= 0
//   - rBorrowDate & rDueDate are present iff eStatus is Borrowing or Returned
//   - rReturnDate is present iff eStatus is Returned
//   - No duplicate books (by SameAs) exist inside lBorrowBooks
class BorrowingSlip : public IToCSV, public IIdentifiable,
                      public std::enable_shared_from_this<BorrowingSlip>
{
private:
    std::string sID = "[DRAFT]";
    Reader* rBorrower = nullptr;
    Librarian* rApprover = nullptr;
    std::optional<DateOnly> rBorrowDate;
    std::optional<DateOnly> rDueDate;
    std::optional<DateOnly> rReturnDate;
    std::vector<Book*> lBorrowBooks;
    SlipStatus eStatus = SlipStatus::Draft;
    long long lTotalFine = 0;

    static constexpr long long DamageFine = 100000;
    static constexpr long long LostFine = 200000;

    void SetIDPrivate(const std::string& value);
    void SetApprover(Librarian* value, const IClock& clock);

public:
    explicit BorrowingSlip(Reader* borrower);

    // Reconstitution constructor used by IStorage when loading historical slips from persistence.
    BorrowingSlip(const std::string& id,
                  Reader* borrower,
                  Librarian* approver,
                  SlipStatus status,
                  const std::optional<DateOnly>& borrowDate,
                  const std::optional<DateOnly>& dueDate,
                  const std::optional<DateOnly>& returnDate,
                  long long totalFine,
                  const std::vector<Book*>& books);

    std::string GetID() const override { return this->sID; }
    Reader* GetBorrower() const { return this->rBorrower; }
    Librarian* GetApprover() const { return this->rApprover; }
    DateOnly GetBorrowDate() const;
    DateOnly GetDueDate() const;
    DateOnly GetReturnDate() const;
    const std::vector<Book*>& GetBorrowBooks() const { return this->lBorrowBooks; }
    SlipStatus GetStatus() const { return this->eStatus; }
    std::string GetStatusMessage() const;
    long long GetTotalFine() const { return this->lTotalFine; }

    void SetID(const std::string& id);
    OperationResult AddBook(Book* book);
    OperationResult RemoveBook(int oneBasedIndex);
    OperationResult SendToLibrary(Library& lib, SlipStatus initStatus);

    void CompleteHandover(Librarian* approver, const IClock& clock);
    void ProcessReturn(int damageNumber, int lostNumber, const IClock& clock);
    void ReaderReset();
    void LibrarianCancel();

    std::string ToCSV() const override;

    BorrowingSlip& operator+=(Book* book);
    BorrowingSlip& operator-=(int oneBasedIndex);
};

#endif
