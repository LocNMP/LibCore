#ifndef DOMAIN_LIBRARY_H
#define DOMAIN_LIBRARY_H

// Phụ trách: TV1 (phần lõi -> Library.cpp) + TV6 (phần quản trị/thống kê -> LibraryAdmin.cpp)
// Header này được chốt sẵn từ đầu để TV1 và TV6 KHÔNG phải cùng sửa một file.

#include "domain/books/Book.h"
#include "domain/borrowing/BorrowingSlip.h"
#include "domain/common/OperationResult.h"
#include "domain/people/Librarian.h"
#include "domain/people/Reader.h"
#include "domain/ports/IClock.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// [TV6] Kết quả thống kê kho sách.
struct BookStats
{
    int total = 0;
    int available = 0;
    int reserved = 0;
    int borrowed = 0;
    int damaged = 0;
    int lost = 0;
};

// [TV6] Một phiếu quá hạn kèm số ngày quá hạn.
struct OverdueSlipInfo
{
    std::shared_ptr<BorrowingSlip> slip;
    int overdueDays = 0;
};

// Aggregate Root managing exclusive ownership of Books, Readers, Librarians (unique_ptr)
// and shared lifecycle of BorrowingSlips (shared_ptr). Follows Rule of Zero.
// Invariant:
//   - sName is non-blank
//   - Every key in dBookStorage / dList_of_Reader / dList_of_Librarian is unique (uppercase trimmed ID)
//   - Order vectors stay strictly synchronized with their corresponding ownership maps
//   - No Book referenced by any BorrowingSlip can be removed (prevents dangling Book*)
//   - Removing a Reader requires 0 debt, 0 active books, and purges their slips before destroying Reader
class Library
{
private:
    std::string sName;
    const IClock& clock;

    std::unordered_map<std::string, std::unique_ptr<Book>> dBookStorage;
    std::vector<Book*> bookOrder;

    std::unordered_map<std::string, std::unique_ptr<Librarian>> dList_of_Librarian;
    std::vector<Librarian*> librarianOrder;

    std::unordered_map<std::string, std::unique_ptr<Reader>> dList_of_Reader;
    std::vector<Reader*> readerOrder;

    std::vector<std::shared_ptr<BorrowingSlip>> lList_of_BorrowingSlip;

    static std::string NormalizeKey(const std::string& id);

public:
    // ===================== [TV1] Lõi: sở hữu, tìm kiếm, mượn–trả, xóa an toàn, phục hồi =====================
    Library(const std::string& name, const IClock& clockRef);

    // Non-copyable (owns unique_ptr resources); Rule of Zero for destructor.
    Library(const Library&) = delete;
    Library& operator=(const Library&) = delete;

    std::string GetName() const { return this->sName; }
    const IClock& GetClock() const { return this->clock; }

    const std::vector<Book*>& GetBookStorage() const { return this->bookOrder; }
    const std::vector<Librarian*>& GetList_of_Librarian() const { return this->librarianOrder; }
    const std::vector<Reader*>& GetList_of_Reader() const { return this->readerOrder; }
    const std::vector<std::shared_ptr<BorrowingSlip>>& GetList_of_BorrowingSlip() const { return this->lList_of_BorrowingSlip; }

    Book* FindBook(const std::string& id) const;
    Reader* FindReader(const std::string& id) const;
    Librarian* FindLibrarian(const std::string& id) const;
    std::shared_ptr<BorrowingSlip> FindSlip(const std::string& slipId) const;

    std::vector<Book*> SearchBook(const std::string& keyword) const;
    void AddSlip(std::shared_ptr<BorrowingSlip> slip);

    std::vector<std::shared_ptr<BorrowingSlip>> GetAllWaitingForPickupSlip() const;
    std::vector<std::shared_ptr<BorrowingSlip>> GetIndividualWaitingForPickupSlips(const std::string& readerId) const;
    std::vector<std::shared_ptr<BorrowingSlip>> GetIndividualActiveSlips(const std::string& readerId) const;
    std::vector<std::shared_ptr<BorrowingSlip>> GetReaderHistory(const std::string& readerId, int limit = 5) const;

    OperationResult AddBook(std::unique_ptr<Book> book);
    OperationResult RemoveBook(const std::string& id);
    OperationResult AddReader(std::unique_ptr<Reader> reader);
    OperationResult RemoveReader(const std::string& id);
    OperationResult AddLibrarian(std::unique_ptr<Librarian> librarian);

    int AdjustBookStatusWhenInterupted();

    // ===================== [TV6] Quản trị kho & thống kê (cài đặt trong LibraryAdmin.cpp) =====================
    OperationResult ChangeBookStatus(const std::string& id, BookStatus newStatus);
    OperationResult UpdateBookLocation(const std::string& id, const std::string& newLocation);
    OperationResult UpdateReaderPhone(const std::string& id, const std::string& newPhone);
    OperationResult CollectPenalty(const std::string& readerId, long long amount);

    std::vector<OverdueSlipInfo> GetOverdueSlips() const;
    std::vector<Reader*> GetDebtorsSorted() const;
    BookStats GetBookStats() const;

    OperationResult AuthenticateLibrarian(const std::string& id, Librarian*& outLibrarian) const;
};

#endif
