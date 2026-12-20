// Phụ trách: TV2 (MC2 - Vòng đời, sở hữu & RAII) - Maintainer của Library



// TODO(TV2): cài đặt nhóm [TV2] trong Library.h:
//   - Constructor, NormalizeKey, Find*, AddSlip (gọi NotifyEvent SLIP_SUBMITTED của TV6), GetAllWaitingForPickupSlip,
//     GetIndividual*, GetReaderHistory.
//   - AddBook / AddReader / AddLibrarian nhận unique_ptr (std::move), đồng bộ map sở hữu và vector thứ tự.
//   - RemoveBook: từ chối nếu sách còn nằm trong bất kỳ phiếu nào (chống dangling Book*).
//   - RemoveReader: chỉ khi hết nợ, hết sách đang mượn; xóa phiếu của độc giả TRƯỚC rồi mới hủy Reader.
//   - AdjustBookStatusWhenInterupted: phục hồi sách Reserved bị treo khi chương trình tắt giữa chừng.
// Phụ trách: TV2 (MC2 - Vòng đời, sở hữu & RAII) - Maintainer của Library



// Phụ trách: TV2 (MC2 - Vòng đời, sở hữu & RAII) - Maintainer của Library


// Phụ trách: TV2 (MC2 - Vòng đời, sở hữu & RAII) - Maintainer của Library

#include "domain/Library.h"
#include "domain/common/DomainUtils.h"
#include "domain/events/LibraryEvent.h"

#include <algorithm>
#include <stdexcept>

std::string Library::NormalizeKey(const std::string& id)
{
    return DomainUtils::Trim(DomainUtils::ToUpperUtf8(id));
}

Library::Library(const std::string& name, const IClock& clockRef)
    : sName(name), clock(clockRef)
{
    if (DomainUtils::IsNullOrWhiteSpace(name))
    {
        throw std::invalid_argument("Tên thư viện không được để trống!");
    }
}

Book* Library::FindBook(const std::string& id) const
{
    if (DomainUtils::IsNullOrWhiteSpace(id)) return nullptr;
    auto it = this->dBookStorage.find(NormalizeKey(id));
    return (it != this->dBookStorage.end()) ? it->second.get() : nullptr;
}

Reader* Library::FindReader(const std::string& id) const
{
    if (DomainUtils::IsNullOrWhiteSpace(id)) return nullptr;
    auto it = this->dList_of_Reader.find(NormalizeKey(id));
    return (it != this->dList_of_Reader.end()) ? it->second.get() : nullptr;
}

Librarian* Library::FindLibrarian(const std::string& id) const
{
    if (DomainUtils::IsNullOrWhiteSpace(id)) return nullptr;
    auto it = this->dList_of_Librarian.find(NormalizeKey(id));
    return (it != this->dList_of_Librarian.end()) ? it->second.get() : nullptr;
}

std::shared_ptr<BorrowingSlip> Library::FindSlip(const std::string& slipId) const
{
    if (DomainUtils::IsNullOrWhiteSpace(slipId)) return nullptr;
    std::string target = NormalizeKey(slipId);
    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (NormalizeKey(slip->GetID()) == target)
        {
            return slip;
        }
    }
    return nullptr;
}

void Library::AddSlip(std::shared_ptr<BorrowingSlip> slip)
{
    if (slip == nullptr || slip->GetBorrowBooks().empty()) return;

    for (const auto& existing : this->lList_of_BorrowingSlip)
    {
        if (existing == slip) return;
    }

    bool isNewSubmission = false;
    if (slip->GetID() == "[DRAFT]")
    {
        int nextNumber = static_cast<int>(this->lList_of_BorrowingSlip.size()) + 1;
        while (this->FindSlip("SLIP" + std::to_string(nextNumber)) != nullptr)
        {
            nextNumber++;
        }
        slip->SetID(std::to_string(nextNumber));
        isNewSubmission = true;
    }

    // Chỉ phiếu vừa được độc giả gửi lên mới phát SLIP_SUBMITTED;
    // phiếu nạp lại từ CSV (đã có mã) thì không phát lại sự kiện cũ.
    std::string borrowerId = slip->GetBorrower()->GetID();
    std::string slipId = slip->GetID();
    this->lList_of_BorrowingSlip.push_back(std::move(slip));

    if (isNewSubmission)
    {
        this->NotifyEvent(LibraryEvent(LibraryEventType::SlipSubmitted, this->clock.Today(), borrowerId, slipId));
    }
}

std::vector<std::shared_ptr<BorrowingSlip>> Library::GetAllWaitingForPickupSlip() const
{
    std::vector<std::shared_ptr<BorrowingSlip>> slips;
    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (slip->GetStatus() == SlipStatus::WaitingForPickup)
        {
            slips.push_back(slip);
        }
    }
    return slips;
}

std::vector<std::shared_ptr<BorrowingSlip>> Library::GetIndividualWaitingForPickupSlips(const std::string& readerId) const
{
    if (DomainUtils::IsNullOrWhiteSpace(readerId)) return {};
    std::string targetId = NormalizeKey(readerId);
    std::vector<std::shared_ptr<BorrowingSlip>> slips;
    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (slip->GetBorrower()->GetID() == targetId && slip->GetStatus() == SlipStatus::WaitingForPickup)
        {
            slips.push_back(slip);
        }
    }
    return slips;
}

std::vector<std::shared_ptr<BorrowingSlip>> Library::GetIndividualActiveSlips(const std::string& readerId) const
{
    if (DomainUtils::IsNullOrWhiteSpace(readerId)) return {};
    std::string targetId = NormalizeKey(readerId);
    std::vector<std::shared_ptr<BorrowingSlip>> slips;
    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (slip->GetBorrower()->GetID() == targetId && slip->GetStatus() == SlipStatus::Borrowing)
        {
            slips.push_back(slip);
        }
    }
    return slips;
}

std::vector<std::shared_ptr<BorrowingSlip>> Library::GetReaderHistory(const std::string& readerId, int limit) const
{
    if (DomainUtils::IsNullOrWhiteSpace(readerId) || limit <= 0) return {};
    std::string targetId = NormalizeKey(readerId);
    std::vector<std::shared_ptr<BorrowingSlip>> slips;
    for (int i = static_cast<int>(this->lList_of_BorrowingSlip.size()) - 1; i >= 0; i--)
    {
        if (this->lList_of_BorrowingSlip[static_cast<size_t>(i)]->GetBorrower()->GetID() == targetId)
        {
            slips.push_back(this->lList_of_BorrowingSlip[static_cast<size_t>(i)]);
            limit--;
            if (limit <= 0) break;
        }
    }
    return slips;
}

OperationResult Library::AddBook(std::unique_ptr<Book> book)
{
    if (book == nullptr)
    {
        throw std::invalid_argument("book không được rỗng!");
    }

    std::string bookId = book->GetID();
    std::string key = NormalizeKey(bookId);
    if (this->dBookStorage.find(key) != this->dBookStorage.end())
    {
        return OperationResult::Fail("[LỖI] Mã sách [" + bookId + "] đã tồn tại trong kho!");
    }

    Book* rawPtr = book.get();
    this->dBookStorage.emplace(key, std::move(book));
    this->bookOrder.push_back(rawPtr);
    return OperationResult::Ok("[THÀNH CÔNG] Đã thêm sách " + bookId + "!");
}

OperationResult Library::RemoveBook(const std::string& id)
{
    Book* book = this->FindBook(id);
    if (book == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy sách có mã [" + id + "] để xóa!");
    }

    if (book->GetStatus() == BookStatus::Reserved || book->GetStatus() == BookStatus::Borrowed)
    {
        return OperationResult::Fail(
            "[TỪ CHỐI] Không thể xóa sách [" + book->GetID() +
            "] vì sách đang có người đặt trước hoặc đang mượn!"
        );
    }

    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        const auto& books = slip->GetBorrowBooks();
        if (std::find(books.begin(), books.end(), book) != books.end())
        {
            return OperationResult::Fail(
                "[TỪ CHỐI] Không thể xóa sách [" + book->GetID() +
                "] vì sách còn nằm trong lịch sử phiếu mượn!"
            );
        }
    }

    std::string bookId = book->GetID();
    std::string key = NormalizeKey(bookId);
    this->bookOrder.erase(std::remove(this->bookOrder.begin(), this->bookOrder.end(), book), this->bookOrder.end());
    this->dBookStorage.erase(key);
    return OperationResult::Ok("[THÀNH CÔNG] Đã xóa sách [" + bookId + "] khỏi kho!");
}

OperationResult Library::AddReader(std::unique_ptr<Reader> reader)
{
    if (reader == nullptr)
    {
        throw std::invalid_argument("reader không được rỗng!");
    }

    std::string readerId = reader->GetID();
    std::string key = NormalizeKey(readerId);
    if (this->dList_of_Reader.find(key) != this->dList_of_Reader.end())
    {
        return OperationResult::Fail("[LỖI] Mã độc giả [" + readerId + "] đã tồn tại trong hệ thống!");
    }

    Reader* rawPtr = reader.get();
    this->dList_of_Reader.emplace(key, std::move(reader));
    this->readerOrder.push_back(rawPtr);
    return OperationResult::Ok("[THÀNH CÔNG] Đã thêm độc giả " + readerId + "!");
}

OperationResult Library::RemoveReader(const std::string& id)
{
    Reader* reader = this->FindReader(id);
    if (reader == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy độc giả có mã [" + id + "] để xóa!");
    }

    if (reader->GetTotalDebt() > 0)
    {
        return OperationResult::Fail(
            "[TỪ CHỐI] Không thể xóa độc giả [" + reader->GetID() +
            "] vì còn nợ phạt " + DomainUtils::FormatNumber(reader->GetTotalDebt()) + " VNĐ!"
        );
    }

    if (reader->GetCurrBorrowAmount() > 0)
    {
        return OperationResult::Fail(
            "[TỪ CHỐI] Không thể xóa độc giả [" + reader->GetID() +
            "] vì đang giữ " + std::to_string(reader->GetCurrBorrowAmount()) + " cuốn sách chưa trả!"
        );
    }

    // Xóa phiếu của độc giả TRƯỚC khi hủy Reader, để không phiếu nào còn giữ Reader* treo.
    int removedSlips = 0;
    for (int i = static_cast<int>(this->lList_of_BorrowingSlip.size()) - 1; i >= 0; i--)
    {
        if (this->lList_of_BorrowingSlip[static_cast<size_t>(i)]->GetBorrower() == reader)
        {
            this->lList_of_BorrowingSlip.erase(this->lList_of_BorrowingSlip.begin() + i);
            removedSlips++;
        }
    }

    std::string readerId = reader->GetID();
    std::string key = NormalizeKey(readerId);
    this->readerOrder.erase(std::remove(this->readerOrder.begin(), this->readerOrder.end(), reader), this->readerOrder.end());
    this->dList_of_Reader.erase(key);

    std::string msg = "[THÀNH CÔNG] Đã xóa độc giả [" + readerId + "] khỏi hệ thống!";
    if (removedSlips > 0)
    {
        msg += "\n[HỆ THỐNG] Đã xóa kèm " + std::to_string(removedSlips) + " phiếu mượn cũ của độc giả.";
    }
    return OperationResult::Ok(msg);
}

OperationResult Library::AddLibrarian(std::unique_ptr<Librarian> librarian)
{
    if (librarian == nullptr)
    {
        throw std::invalid_argument("librarian không được rỗng!");
    }

    std::string libId = librarian->GetID();
    std::string key = NormalizeKey(libId);
    if (this->dList_of_Librarian.find(key) != this->dList_of_Librarian.end())
    {
        return OperationResult::Fail("[LỖI] Mã thủ thư [" + libId + "] đã tồn tại!");
    }

    Librarian* rawPtr = librarian.get();
    this->dList_of_Librarian.emplace(key, std::move(librarian));
    this->librarianOrder.push_back(rawPtr);
    return OperationResult::Ok("[THÀNH CÔNG] Đã thêm thủ thư " + libId + "!");
}

int Library::AdjustBookStatusWhenInterupted()
{
    int fixedCount = 0;
    for (Book* book : this->bookOrder)
    {
        if (book->GetStatus() == BookStatus::Reserved)
        {
            bool isReservedInWaitingSlip = false;
            for (const auto& slip : this->lList_of_BorrowingSlip)
            {
                if (slip->GetStatus() != SlipStatus::WaitingForPickup) continue;
                const auto& books = slip->GetBorrowBooks();
                if (std::find(books.begin(), books.end(), book) != books.end())
                {
                    isReservedInWaitingSlip = true;
                    break;
                }
            }

            if (!isReservedInWaitingSlip)
            {
                book->ChangeStatus(BookStatus::Available);
                fixedCount++;
            }
        }
    }
    return fixedCount;
}
