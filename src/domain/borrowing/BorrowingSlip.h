#ifndef DOMAIN_BORROWING_BORROWINGSLIP_H
#define DOMAIN_BORROWING_BORROWINGSLIP_H

// Phụ trách: TV1 (máy trạng thái -> BorrowingSlip.cpp) + TV4 (giỏ đặt trước & Undo YC1 -> BorrowingSlipCart.cpp)
// Header được chốt sẵn để TV1 và TV4 KHÔNG phải cùng sửa một file .cpp.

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

// [TV4 - YC1] Loại thao tác giỏ đặt trước có thể hoàn tác.
enum class CartActionType
{
    Add,
    Remove
};

// [TV4 - YC1] Một bước thao tác giỏ đã thực hiện, đủ thông tin để đảo ngược đúng vị trí.
struct CartAction
{
    CartActionType type;
    Book* book;        // quan sát, không sở hữu (Library sở hữu Book)
    int position;      // chỉ số 0-based của sách trong lBorrowBooks tại thời điểm thao tác
};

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
//   - [YC1] undoStack is non-empty only while eStatus is Draft; it is cleared by SendToLibrary() and ReaderReset()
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

    // [TV4 - YC1] Lịch sử thao tác giỏ, phần tử cuối là thao tác gần nhất.
    std::vector<CartAction> undoStack;

    static constexpr long long DamageFine = 100000;
    static constexpr long long LostFine = 200000;

    // [TV1]
    void SetIDPrivate(const std::string& value);
    void SetApprover(Librarian* value, const IClock& clock);

    // [TV1] Luật "được phép đưa sách này vào giỏ": đang Draft, sách khác null, không trùng SameAs,
    // book->CanBorrowBy(*rBorrower) thành công (sẵn sàng, còn hạn mức...). Dùng chung cho AddBook và Undo.
    OperationResult ValidateCanAddBook(const Book* book) const;

    // [TV4 - YC1] Xóa sạch lịch sử hoàn tác (gọi trong SendToLibrary và ReaderReset).
    void ClearUndoHistory();

public:
    // ===================== [TV1] Máy trạng thái (BorrowingSlip.cpp) =====================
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
    OperationResult SendToLibrary(Library& lib, SlipStatus initStatus);

    void CompleteHandover(Librarian* approver, const IClock& clock);
    void ProcessReturn(int damageNumber, int lostNumber, const IClock& clock);
    void LibrarianCancel();

    std::string ToCSV() const override;

    // ===================== [TV4 - YC1] Giỏ đặt trước & Hoàn tác (BorrowingSlipCart.cpp) =====================
    OperationResult AddBook(Book* book);
    OperationResult RemoveBook(int oneBasedIndex);
    void ReaderReset();

    bool CanUndoCartAction() const;
    OperationResult UndoLastCartAction();

    BorrowingSlip& operator+=(Book* book);
    BorrowingSlip& operator-=(int oneBasedIndex);
};

#endif
