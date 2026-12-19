#ifndef DOMAIN_LIBRARY_H
#define DOMAIN_LIBRARY_H

// Phụ trách: TV2 (Maintainer). Mỗi nhóm hàm do một thành viên cài đặt trong file .cpp RIÊNG:
//   [TV2] Library.cpp        - lõi sở hữu, xóa an toàn, phục hồi (MC2)
//   [TV1] LibraryGuards.cpp  - chốt chặn quản trị kho & thu phạt (MC1)
//   [TV3] LibrarySearch.cpp  - tra cứu đa hình (MC3)
//   [TV5] LibraryStats.cpp   - thống kê & xác thực thủ thư (YC2)
//   [TV6] LibraryEvents.cpp  - thông báo sự kiện & xử lý phiếu tại quầy (YC3)
// Header được chốt sẵn từ đầu nên mọi người KHÔNG phải cùng sửa một file .cpp.

#include "domain/books/Book.h"
#include "domain/borrowing/BorrowingSlip.h"
#include "domain/common/OperationResult.h"
#include "domain/events/INotificationListener.h"
#include "domain/people/Librarian.h"
#include "domain/people/Reader.h"
#include "domain/ports/IClock.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// [TV5] Kết quả thống kê kho sách.
struct BookStats
{
    int total = 0;
    int available = 0;
    int reserved = 0;
    int borrowed = 0;
    int damaged = 0;
    int lost = 0;
};

// [TV5] Một phiếu quá hạn kèm số ngày quá hạn.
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
//   - [YC3] listeners holds non-owning, non-null, unique observers; Library never deletes them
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

    // [TV6] Kênh nhận thông báo: con trỏ quan sát, KHÔNG sở hữu.
    std::vector<INotificationListener*> listeners;

    // [TV2]
    static std::string NormalizeKey(const std::string& id);

    // [TV6] Phát sự kiện tới mọi listener (TV1 gọi trong CollectPenalty, TV2 gọi trong AddSlip).
    void NotifyEvent(const LibraryEvent& event) const;

public:
    // ===================== [TV2] Lõi: sở hữu, tra cứu theo mã, xóa an toàn, phục hồi (Library.cpp) =====================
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

    // ===================== [TV1] Chốt chặn quản trị kho & thu phạt (LibraryGuards.cpp) =====================
    OperationResult ChangeBookStatus(const std::string& id, BookStatus newStatus);
    OperationResult UpdateBookLocation(const std::string& id, const std::string& newLocation);
    OperationResult UpdateReaderPhone(const std::string& id, const std::string& newPhone);
    OperationResult CollectPenalty(const std::string& readerId, long long amount);

    // ===================== [TV3] Tra cứu đa hình (LibrarySearch.cpp) =====================
    std::vector<Book*> SearchBook(const std::string& keyword) const;

    // ===================== [TV5] Thống kê & xác thực thủ thư (LibraryStats.cpp) =====================
    std::vector<OverdueSlipInfo> GetOverdueSlips() const;
    std::vector<Reader*> GetDebtorsSorted() const;
    BookStats GetBookStats() const;
    OperationResult AuthenticateLibrarian(const std::string& id, Librarian*& outLibrarian) const;

    // ===================== [TV6] Thông báo sự kiện & xử lý phiếu tại quầy (LibraryEvents.cpp) =====================
    void AddNotificationListener(INotificationListener* listener);
    void RemoveNotificationListener(INotificationListener* listener);

    OperationResult HandoverSlip(const std::string& slipId, Librarian* approver);
    OperationResult ReturnSlip(const std::string& slipId, int damagedCount, int lostCount);
    OperationResult CancelSlip(const std::string& slipId);
};

#endif
