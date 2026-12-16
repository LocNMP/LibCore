#include "Library.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

void Library::SetName(const std::string& value)
{
    if (StringUtils::IsNullOrWhiteSpace(value))
    {
        throw std::invalid_argument("Tên thư viện không được để trống!");
    }
    this->sName = value;
}

Library::Library(const std::string& name)
{
    this->SetName(name);
}

Library::~Library()
{
}

Book* Library::FindBook(const std::string& id) const
{
    return FindById(this->dBookStorage, id);
}

Reader* Library::FindReader(const std::string& id) const
{
    return FindById(this->dList_of_Reader, id);
}

Librarian* Library::FindLibrarian(const std::string& id) const
{
    return FindById(this->dList_of_Librarian, id);
}

std::shared_ptr<BorrowingSlip> Library::FindSlip(const std::string& slipId) const
{
    if (StringUtils::IsNullOrWhiteSpace(slipId))
    {
        return nullptr;
    }

    std::string target = StringUtils::Trim(StringUtils::ToUpper(slipId));
    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (StringUtils::Trim(StringUtils::ToUpper(slip->GetID())) == target)
        {
            return slip;
        }
    }
    return nullptr;
}

std::vector<Book*> Library::SearchBook(const std::string& keyword) const
{
    std::vector<Book*> matchedBooks;

    if (StringUtils::IsNullOrWhiteSpace(keyword))
    {
        for (Book* book : this->GetBookStorage())
        {
            matchedBooks.push_back(book);
        }
        return matchedBooks;
    }

    std::string key = StringUtils::ToUpper(StringUtils::Trim(keyword));

    for (Book* book : this->GetBookStorage())
    {
        std::vector<std::string> keys = book->GetSearchKeys();
        bool isMatch = false;

        for (const std::string& k : keys)
        {
            if (!StringUtils::IsNullOrWhiteSpace(k))
            {
                std::string bookKey = StringUtils::ToUpper(StringUtils::Trim(k));

                if (StringUtils::Contains(bookKey, key))
                {
                    isMatch = true;
                    break;
                }
            }
        }

        if (isMatch)
        {
            matchedBooks.push_back(book);
        }
    }

    return matchedBooks;
}

void Library::AddSlip(std::shared_ptr<BorrowingSlip> slip)
{
    if (slip == nullptr || slip->GetBorrowBooks().empty()) return;

    for (const auto& existing : this->lList_of_BorrowingSlip)
    {
        if (existing == slip) return;
    }

    if (slip->GetID() == "[DRAFT]")
    {
        int nextNumber = static_cast<int>(this->GetList_of_BorrowingSlip().size()) + 1;
        while (this->FindSlip("SLIP" + std::to_string(nextNumber)) != nullptr)
        {
            nextNumber++;
        }
        slip->SetID(std::to_string(nextNumber));
    }

    this->lList_of_BorrowingSlip.push_back(slip);
}

std::vector<std::shared_ptr<BorrowingSlip>> Library::GetAllWaitingForPickupSlip() const
{
    std::vector<std::shared_ptr<BorrowingSlip>> Slips;
    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (slip->GetStatus() == SlipStatus::WaitingForPickup)
        {
            Slips.push_back(slip);
        }
    }
    return Slips;
}

std::vector<std::shared_ptr<BorrowingSlip>> Library::GetIndividualWaitingForPickupSlips(const std::string& readerId) const
{
    if (StringUtils::IsNullOrWhiteSpace(readerId))
    {
        return std::vector<std::shared_ptr<BorrowingSlip>>();
    }
    std::string targetId = StringUtils::Trim(StringUtils::ToUpper(readerId));
    std::vector<std::shared_ptr<BorrowingSlip>> Slips;
    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (slip->GetBorrower()->GetID() == targetId && slip->GetStatus() == SlipStatus::WaitingForPickup)
        {
            Slips.push_back(slip);
        }
    }
    return Slips;
}

std::vector<std::shared_ptr<BorrowingSlip>> Library::GetIndividualActiveSlips(const std::string& readerId) const
{
    if (StringUtils::IsNullOrWhiteSpace(readerId))
    {
        return std::vector<std::shared_ptr<BorrowingSlip>>();
    }
    std::string targetId = StringUtils::Trim(StringUtils::ToUpper(readerId));
    std::vector<std::shared_ptr<BorrowingSlip>> Slips;
    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (slip->GetBorrower()->GetID() == targetId && slip->GetStatus() == SlipStatus::Borrowing)
        {
            Slips.push_back(slip);
        }
    }
    return Slips;
}

std::vector<std::shared_ptr<BorrowingSlip>> Library::GetReaderHistory(const std::string& readerId, int limit) const
{
    if (StringUtils::IsNullOrWhiteSpace(readerId))
    {
        return std::vector<std::shared_ptr<BorrowingSlip>>();
    }
    std::string targetId = StringUtils::Trim(StringUtils::ToUpper(readerId));
    std::vector<std::shared_ptr<BorrowingSlip>> Slips;
    for (int i = static_cast<int>(this->lList_of_BorrowingSlip.size()) - 1; i >= 0; i--)
    {
        if (this->lList_of_BorrowingSlip[i]->GetBorrower()->GetID() == targetId)
        {
            Slips.push_back(this->lList_of_BorrowingSlip[i]);
            limit = limit - 1;
        }

        if (limit <= 0)
        {
            break;
        }
    }
    return Slips;
}

bool Library::AddBook(std::unique_ptr<Book> book)
{
    if (book == nullptr) throw std::invalid_argument("book không được rỗng!");

    std::string dupMsg = "[LỖI] Mã sách [" + book->GetID() + "] đã tồn tại trong kho!";
    return AddIfNotExists(this->dBookStorage, this->bookOrder, std::move(book), dupMsg);
}

bool Library::RemoveBook(const std::string& id)
{
    Book* book = this->FindBook(id);
    if (book == nullptr)
    {
        std::cout << "[LỖI] Không tìm thấy sách có mã [" << id << "] để xóa!" << std::endl;
        return false;
    }

    if (book->GetStatus() == BookStatus::Reserved || book->GetStatus() == BookStatus::Borrowed)
    {
        std::cout << "[TỪ CHỐI] Không thể xóa sách [" << book->GetID()
                  << "] vì sách đang có người đặt trước hoặc đang mượn!" << std::endl;
        return false;
    }

    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        const auto& books = slip->GetBorrowBooks();
        if (std::find(books.begin(), books.end(), book) != books.end())
        {
            std::cout << "[TỪ CHỐI] Không thể xóa sách [" << book->GetID()
                      << "] vì sách còn nằm trong lịch sử phiếu mượn!" << std::endl;
            return false;
        }
    }

    std::string bookId = book->GetID();
    std::string key = StringUtils::Trim(StringUtils::ToUpper(bookId));
    this->bookOrder.erase(std::remove(this->bookOrder.begin(), this->bookOrder.end(), book), this->bookOrder.end());
    this->dBookStorage.erase(key);
    std::cout << "[THÀNH CÔNG] Đã xóa sách [" << bookId << "] khỏi kho!" << std::endl;
    return true;
}

bool Library::AddReader(std::unique_ptr<Reader> reader)
{
    if (reader == nullptr) throw std::invalid_argument("reader không được rỗng!");

    std::string dupMsg = "[LỖI] Mã độc giả [" + reader->GetID() + "] đã tồn tại trong hệ thống!";
    return AddIfNotExists(this->dList_of_Reader, this->readerOrder, std::move(reader), dupMsg);
}

bool Library::RemoveReader(const std::string& id)
{
    Reader* reader = this->FindReader(id);
    if (reader == nullptr)
    {
        std::cout << "[LỖI] Không tìm thấy độc giả có mã [" << id << "] để xóa!" << std::endl;
        return false;
    }

    if (reader->GetTotalDebt() > 0)
    {
        std::cout << "[TỪ CHỐI] Không thể xóa độc giả [" << reader->GetID()
                  << "] vì còn nợ phạt " << StringUtils::FormatNumber(reader->GetTotalDebt()) << " VNĐ!" << std::endl;
        return false;
    }

    if (reader->GetCurrBorrowAmount() > 0)
    {
        std::cout << "[TỪ CHỐI] Không thể xóa độc giả [" << reader->GetID()
                  << "] vì đang giữ " << reader->GetCurrBorrowAmount() << " cuốn sách chưa trả!" << std::endl;
        return false;
    }

    int removedSlips = 0;
    for (int i = static_cast<int>(this->lList_of_BorrowingSlip.size()) - 1; i >= 0; i--)
    {
        if (this->lList_of_BorrowingSlip[i]->GetBorrower() == reader)
        {
            this->lList_of_BorrowingSlip.erase(this->lList_of_BorrowingSlip.begin() + i);
            removedSlips++;
        }
    }

    std::string readerId = reader->GetID();
    std::string key = StringUtils::Trim(StringUtils::ToUpper(readerId));
    this->readerOrder.erase(std::remove(this->readerOrder.begin(), this->readerOrder.end(), reader), this->readerOrder.end());
    this->dList_of_Reader.erase(key);
    std::cout << "[THÀNH CÔNG] Đã xóa độc giả [" << readerId << "] khỏi hệ thống!" << std::endl;
    if (removedSlips > 0)
    {
        std::cout << "[HỆ THỐNG] Đã xóa kèm " << removedSlips << " phiếu mượn cũ của độc giả." << std::endl;
    }
    return true;
}

bool Library::AddLibrarian(std::unique_ptr<Librarian> librarian)
{
    if (librarian == nullptr) throw std::invalid_argument("librarian không được rỗng!");

    std::string dupMsg = "[LỖI] Mã thủ thư [" + librarian->GetID() + "] đã tồn tại!";
    return AddIfNotExists(this->dList_of_Librarian, this->librarianOrder, std::move(librarian), dupMsg);
}

void Library::AdjustBookStatusWhenInterupted()
{
    for (Book* book : this->bookOrder)
    {
        if (book->GetStatus() == BookStatus::Reserved)
        {
            bool isReserved = false;
            for (const auto& slip : this->lList_of_BorrowingSlip)
            {
                if (slip->GetStatus() != SlipStatus::WaitingForPickup)
                {
                    continue;
                }
                const auto& books = slip->GetBorrowBooks();
                if (std::find(books.begin(), books.end(), book) != books.end())
                {
                    isReserved = true;
                    break;
                }
            }

            if (!isReserved)
            {
                book->ChangeStatus(BookStatus::Available);
            }
        }
    }
}
