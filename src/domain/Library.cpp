// Phụ trách: TV2 (MC2 - Vòng đời, sở hữu & RAII) - Maintainer của Library

#include "domain/Library.h"

// TODO(TV2): cài đặt nhóm [TV2] trong Library.h:
//   - Constructor, NormalizeKey, Find*, AddSlip (gọi NotifyEvent SLIP_SUBMITTED của TV6), GetAllWaitingForPickupSlip,
//     GetIndividual*, GetReaderHistory.
//   - AddBook / AddReader / AddLibrarian nhận unique_ptr (std::move), đồng bộ map sở hữu và vector thứ tự.
//   - RemoveBook: từ chối nếu sách còn nằm trong bất kỳ phiếu nào (chống dangling Book*).
//   - RemoveReader: chỉ khi hết nợ, hết sách đang mượn; xóa phiếu của độc giả TRƯỚC rồi mới hủy Reader.
//   - AdjustBookStatusWhenInterupted: phục hồi sách Reserved bị treo khi chương trình tắt giữa chừng.
// Phụ trách: TV2 (MC2 - Vòng đời, sở hữu & RAII) - Maintainer của Library



// Phụ trách: TV2 (MC2 - Vòng đời, sở hữu & RAII) - Maintainer của Library


#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace
{
    std::string Trim(const std::string& text)
    {
        auto start = std::find_if_not(text.begin(), text.end(), [](unsigned char ch) {
            return std::isspace(ch);
        });
        auto end = std::find_if_not(text.rbegin(), text.rend(), [](unsigned char ch) {
            return std::isspace(ch);
        }).base();

        if (start >= end)
        {
            return "";
        }
        return std::string(start, end);
    }
}

// ===================== Private Helpers =====================

std::string Library::NormalizeKey(const std::string& id)
{
    std::string key = Trim(id);
    std::transform(key.begin(), key.end(), key.begin(), [](unsigned char ch) {
        return static_cast<char>(std::toupper(ch));
    });
    return key;
}

// ===================== Constructor =====================

Library::Library(const std::string& name, const IClock& clockRef)
    : sName(Trim(name)), clock(clockRef)
{
    if (this->sName.empty())
    {
        throw std::invalid_argument("Library name must not be blank.");
    }
}

// ===================== Tra cứu theo mã =====================

Book* Library::FindBook(const std::string& id) const
{
    const std::string key = NormalizeKey(id);
    if (key.empty())
    {
        return nullptr;
    }

    auto it = this->dBookStorage.find(key);
    return (it != this->dBookStorage.end()) ? it->second.get() : nullptr;
}

Reader* Library::FindReader(const std::string& id) const
{
    const std::string key = NormalizeKey(id);
    if (key.empty())
    {
        return nullptr;
    }

    auto it = this->dList_of_Reader.find(key);
    return (it != this->dList_of_Reader.end()) ? it->second.get() : nullptr;
}

Librarian* Library::FindLibrarian(const std::string& id) const
{
    const std::string key = NormalizeKey(id);
    if (key.empty())
    {
        return nullptr;
    }

    auto it = this->dList_of_Librarian.find(key);
    return (it != this->dList_of_Librarian.end()) ? it->second.get() : nullptr;
}

std::shared_ptr<BorrowingSlip> Library::FindSlip(const std::string& slipId) const
{
    const std::string key = NormalizeKey(slipId);
    if (key.empty())
    {
        return nullptr;
    }

    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (slip && NormalizeKey(slip->GetID()) == key)
        {
            return slip;
        }
    }
    return nullptr;
}

// ===================== Quản lý phiếu mượn =====================

void Library::AddSlip(std::shared_ptr<BorrowingSlip> slip)
{
    if (!slip)
    {
        return;
    }

    const std::string slipKey = NormalizeKey(slip->GetID());
    if (slipKey.empty() || FindSlip(slipKey) != nullptr)
    {
        return;
    }

    this->lList_of_BorrowingSlip.push_back(slip);

    // Phát sự kiện SlipSubmitted khi phiếu ở trạng thái chờ nhận (tránh bắn nhầm khi load lịch sử)
    if (slip->GetStatus() == SlipStatus::WaitingForPickup && slip->GetBorrower() != nullptr)
    {
        LibraryEvent event(
            LibraryEventType::SlipSubmitted,
            this->clock.Today(),
            slip->GetBorrower()->GetID(),
            slip->GetID(),
            0);
        NotifyEvent(event);
    }
}

std::vector<std::shared_ptr<BorrowingSlip>> Library::GetAllWaitingForPickupSlip() const
{
    std::vector<std::shared_ptr<BorrowingSlip>> result;
    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (slip && slip->GetStatus() == SlipStatus::WaitingForPickup)
        {
            result.push_back(slip);
        }
    }
    return result;
}

std::vector<std::shared_ptr<BorrowingSlip>> Library::GetIndividualWaitingForPickupSlips(const std::string& readerId) const
{
    std::vector<std::shared_ptr<BorrowingSlip>> result;
    const std::string targetKey = NormalizeKey(readerId);
    if (targetKey.empty())
    {
        return result;
    }

    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (slip &&
            slip->GetBorrower() != nullptr &&
            NormalizeKey(slip->GetBorrower()->GetID()) == targetKey &&
            slip->GetStatus() == SlipStatus::WaitingForPickup)
        {
            result.push_back(slip);
        }
    }
    return result;
}

std::vector<std::shared_ptr<BorrowingSlip>> Library::GetIndividualActiveSlips(const std::string& readerId) const
{
    std::vector<std::shared_ptr<BorrowingSlip>> result;
    const std::string targetKey = NormalizeKey(readerId);
    if (targetKey.empty())
    {
        return result;
    }

    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (slip &&
            slip->GetBorrower() != nullptr &&
            NormalizeKey(slip->GetBorrower()->GetID()) == targetKey &&
            slip->GetStatus() == SlipStatus::Borrowing)
        {
            result.push_back(slip);
        }
    }
    return result;
}

std::vector<std::shared_ptr<BorrowingSlip>> Library::GetReaderHistory(const std::string& readerId, int limit) const
{
    std::vector<std::shared_ptr<BorrowingSlip>> result;
    const std::string targetKey = NormalizeKey(readerId);
    if (targetKey.empty() || limit <= 0)
    {
        return result;
    }

    // Duyệt ngược để lấy các phiếu mới nhất trước
    for (auto it = this->lList_of_BorrowingSlip.rbegin();
         it != this->lList_of_BorrowingSlip.rend() && static_cast<int>(result.size()) < limit;
         ++it)
    {
        const auto& slip = *it;
        if (slip &&
            slip->GetBorrower() != nullptr &&
            NormalizeKey(slip->GetBorrower()->GetID()) == targetKey)
        {
            result.push_back(slip);
        }
    }
    return result;
}

// ===================== Thêm / Xóa thực thể (RAII & Đồng bộ thứ tự) =====================

OperationResult Library::AddBook(std::unique_ptr<Book> book)
{
    if (!book)
    {
        return OperationResult::Fail("Book pointer is null.");
    }

    const std::string key = NormalizeKey(book->GetID());
    if (key.empty())
    {
        return OperationResult::Fail("Book ID must not be empty.");
    }

    if (this->dBookStorage.find(key) != this->dBookStorage.end())
    {
        return OperationResult::Fail("Book ID already exists: " + key);
    }

    Book* rawPtr = book.get();
    this->dBookStorage.emplace(key, std::move(book));
    this->bookOrder.push_back(rawPtr);

    return OperationResult::Ok("Book added successfully.");
}

OperationResult Library::RemoveBook(const std::string& id)
{
    const std::string key = NormalizeKey(id);
    auto it = this->dBookStorage.find(key);
    if (it == this->dBookStorage.end())
    {
        return OperationResult::Fail("Book not found: " + key);
    }

    Book* targetBook = it->second.get();

    // Chốt chặn an toàn: từ chối xóa nếu sách còn nằm trong BẤT KỲ phiếu mượn nào (chống dangling Book*)
    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (!slip)
        {
            continue;
        }
        for (const Book* bookInSlip : slip->GetBorrowBooks())
        {
            if (bookInSlip == targetBook)
            {
                return OperationResult::Fail("Cannot remove book referenced by an existing borrowing slip.");
            }
        }
    }

    // Đồng bộ xóa khỏi vector thứ tự trước khi hủy unique_ptr
    this->bookOrder.erase(
        std::remove(this->bookOrder.begin(), this->bookOrder.end(), targetBook),
        this->bookOrder.end());

    this->dBookStorage.erase(it);
    return OperationResult::Ok("Book removed successfully.");
}

OperationResult Library::AddReader(std::unique_ptr<Reader> reader)
{
    if (!reader)
    {
        return OperationResult::Fail("Reader pointer is null.");
    }

    const std::string key = NormalizeKey(reader->GetID());
    if (key.empty())
    {
        return OperationResult::Fail("Reader ID must not be empty.");
    }

    if (this->dList_of_Reader.find(key) != this->dList_of_Reader.end())
    {
        return OperationResult::Fail("Reader ID already exists: " + key);
    }

    Reader* rawPtr = reader.get();
    this->dList_of_Reader.emplace(key, std::move(reader));
    this->readerOrder.push_back(rawPtr);

    return OperationResult::Ok("Reader added successfully.");
}

OperationResult Library::RemoveReader(const std::string& id)
{
    const std::string key = NormalizeKey(id);
    auto it = this->dList_of_Reader.find(key);
    if (it == this->dList_of_Reader.end())
    {
        return OperationResult::Fail("Reader not found: " + key);
    }

    Reader* targetReader = it->second.get();

    // Điều kiện 1: Hết nợ phạt
    if (targetReader->GetTotalDebt() > 0)
    {
        return OperationResult::Fail("Cannot remove reader with unpaid penalty debt.");
    }

    // Điều kiện 2: Hết sách đang mượn và không còn phiếu đang mở
    if (targetReader->GetCurrBorrowAmount() > 0 ||
        !GetIndividualActiveSlips(key).empty() ||
        !GetIndividualWaitingForPickupSlips(key).empty())
    {
        return OperationResult::Fail("Cannot remove reader with active or waiting-for-pickup slips.");
    }

    // Bắt buộc: Xóa toàn bộ phiếu của độc giả TRƯỚC khi hủy Reader (tránh dangling Reader*)
    this->lList_of_BorrowingSlip.erase(
        std::remove_if(
            this->lList_of_BorrowingSlip.begin(),
            this->lList_of_BorrowingSlip.end(),
            [targetReader](const std::shared_ptr<BorrowingSlip>& slip) {
                return slip && slip->GetBorrower() == targetReader;
            }),
        this->lList_of_BorrowingSlip.end());

    // Đồng bộ xóa khỏi vector thứ tự rồi mới hủy unique_ptr
    this->readerOrder.erase(
        std::remove(this->readerOrder.begin(), this->readerOrder.end(), targetReader),
        this->readerOrder.end());

    this->dList_of_Reader.erase(it);
    return OperationResult::Ok("Reader removed successfully.");
}

OperationResult Library::AddLibrarian(std::unique_ptr<Librarian> librarian)
{
    if (!librarian)
    {
        return OperationResult::Fail("Librarian pointer is null.");
    }

    const std::string key = NormalizeKey(librarian->GetID());
    if (key.empty())
    {
        return OperationResult::Fail("Librarian ID must not be empty.");
    }

    if (this->dList_of_Librarian.find(key) != this->dList_of_Librarian.end())
    {
        return OperationResult::Fail("Librarian ID already exists: " + key);
    }

    Librarian* rawPtr = librarian.get();
    this->dList_of_Librarian.emplace(key, std::move(librarian));
    this->librarianOrder.push_back(rawPtr);

    return OperationResult::Ok("Librarian added successfully.");
}

// ===================== Phục hồi trạng thái sách bị treo =====================

int Library::AdjustBookStatusWhenInterupted()
{
    // Tập hợp các cuốn sách THỰC SỰ đang được giữ bởi phiếu WaitingForPickup hợp lệ
    std::unordered_set<const Book*> legitimatelyReserved;
    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (slip && slip->GetStatus() == SlipStatus::WaitingForPickup)
        {
            for (const Book* book : slip->GetBorrowBooks())
            {
                if (book != nullptr)
                {
                    legitimatelyReserved.insert(book);
                }
            }
        }
    }

    // Mọi sách đang ở trạng thái Reserved nhưng không thuộc phiếu WaitingForPickup nào -> bị treo -> trả về Available
    int adjustedCount = 0;
    for (Book* book : this->bookOrder)
    {
        if (book &&
            book->GetStatus() == BookStatus::Reserved &&
            legitimatelyReserved.find(book) == legitimatelyReserved.end())
        {
            book->ChangeStatus(BookStatus::Available);
            ++adjustedCount;
        }
    }

    return adjustedCount;
}