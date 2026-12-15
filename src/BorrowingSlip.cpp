#include "BorrowingSlip.h"
#include "Book.h"
#include "Reader.h"
#include "Librarian.h"
#include "Library.h"

#include <cmath>
#include <iostream>
#include <stdexcept>

void BorrowingSlip::SetIDPrivate(const std::string& value)
{
    if (value == "[DRAFT]")
    {
        this->sID = value;
        return;
    }
    if (this->sID != "[DRAFT]")
    {
        throw std::runtime_error("Phiếu mượn đã có mã định danh là " + this->sID + "!");
    }

    if (StringUtils::IsNullOrWhiteSpace(value))
    {
        throw std::invalid_argument("Mã phiếu mượn không được để trống!");
    }

    std::string normalized = StringUtils::Trim(StringUtils::ToUpper(value));

    if (StringUtils::StartsWith(normalized, "SLIP"))
    {
        std::string suffix = normalized.substr(4);
        if (suffix.empty() || !StringUtils::AllDigits(suffix))
        {
            throw std::invalid_argument("Hậu tố sau tiền tố 'SLIP' của mã phiếu chỉ có thể là số!");
        }
        this->sID = normalized;
    }
    else
    {
        if (!StringUtils::AllDigits(normalized))
        {
            throw std::invalid_argument("Hậu tố sau tiền tố 'SLIP' của mã phiếu chỉ có thể là số!");
        }
        this->sID = "SLIP" + normalized;
    }
}

void BorrowingSlip::SetBorrower(Reader* value)
{
    if (value == nullptr)
    {
        throw std::invalid_argument("Không thể xác định độc giả mượn sách tạo phiếu!");
    }
    this->rBorrower = value;
}

void BorrowingSlip::SetApprover(Librarian* value)
{
    if (value == nullptr)
    {
        throw std::invalid_argument("Không thể xác định thủ thư tiến hành duyệt phiếu!");
    }
    if (!value->CheckOnDuty())
    {
        throw std::invalid_argument("Thủ thư này không phải người đang tiến hành trực ca lúc tiến hành xác nhận phiếu!");
    }
    this->rApprover = value;
}

void BorrowingSlip::SetStatus(SlipStatus value)
{
    if (value < SlipStatus::Draft || value > SlipStatus::Cancelled)
    {
        throw std::invalid_argument("Không chấp nhận trạng thái không xác định!");
    }
    this->eStatus = value;
}

void BorrowingSlip::SetTotalFine(long long value)
{
    if (value < 0)
    {
        throw std::invalid_argument("Tổng phạt của một phiếu mượn không thể âm!");
    }
    this->lTotalFine = value;
}

DateOnly BorrowingSlip::GetBorrowDate() const
{
    if (this->GetStatus() != SlipStatus::Returned && this->GetStatus() != SlipStatus::Borrowing)
    {
        throw std::runtime_error("Phiếu mượn này chưa được hoàn thiện!");
    }
    return this->rBorrowDate;
}

DateOnly BorrowingSlip::GetDueDate() const
{
    if (this->GetStatus() != SlipStatus::Returned && this->GetStatus() != SlipStatus::Borrowing)
    {
        throw std::runtime_error("Phiếu mượn " + this->GetID() + " chưa được hoàn thiện!");
    }
    return this->rDueDate;
}

DateOnly BorrowingSlip::GetReturnDate() const
{
    if (this->GetStatus() != SlipStatus::Returned)
    {
        throw std::runtime_error("Phiếu mượn " + this->GetID() + " chưa được xử lý qua quá trình trả sách!");
    }
    return this->rReturnDate;
}

BorrowingSlip::BorrowingSlip(Reader* borrower)
{
    this->SetBorrower(borrower);
    this->SetStatus(SlipStatus::Draft);
}

BorrowingSlip::BorrowingSlip(const std::string& id, Reader* borrower, Librarian* approver,
                             SlipStatus status, const DateOnly& borrowDate,
                             const DateOnly& dueDate, const DateOnly& returnDate,
                             long long totalFine, const std::vector<Book*>& books)
{
    this->sID = id;
    this->SetBorrower(borrower);
    this->lBorrowBooks = books;
    this->SetStatus(status);
    this->rBorrowDate = borrowDate;
    this->rDueDate = dueDate;
    this->rReturnDate = returnDate;

    if (approver != nullptr)
    {
        this->rApprover = approver;
    }

    this->lTotalFine = totalFine;
}

void BorrowingSlip::SetID(const std::string& id)
{
    if (this->GetID() == "[DRAFT]")
    {
        this->SetIDPrivate(id);
    }
}

void BorrowingSlip::SentToDataBase(Library& Lib, SlipStatus initStatus)
{
    if (this->lBorrowBooks.empty())
    {
        std::cout << "[LỖI] Giỏ sách đang trống, không thể gửi phiếu!" << std::endl;
        return;
    }

    this->SetStatus(initStatus);

    Lib.AddSlip(shared_from_this());

    std::cout << "[THÀNH CÔNG] Phiếu mượn #" << this->GetID() << " đã được gửi thành công!" << std::endl;
}

void BorrowingSlip::CompleteHandover(Librarian* Approver)
{
    this->SetApprover(Approver);
    this->rBorrowDate = DateOnly::Today();
    this->rDueDate = this->rBorrowDate.AddDays(this->GetBorrower()->GetMaxBorrowPeriod());
    this->SetStatus(SlipStatus::Borrowing);
    for (Book* book : this->lBorrowBooks)
    {
        book->ChangeStatus(BookStatus::Borrowed);
    }
}

void BorrowingSlip::ProcessReturn(int DamageNumber, int LostNumber)
{
    long long IfFine = 0;
    for (Book* book : this->lBorrowBooks)
    {
        IfFine += book->GetOverdateFined();
    }

    this->rReturnDate = DateOnly::Today();
    this->SetStatus(SlipStatus::Returned);
    if (!this->lBorrowBooks.empty())
    {
        this->GetBorrower()->DecreaseBorrowAmount(static_cast<int>(this->GetBorrowBooks().size()));
    }

    long long lateFine = 0;
    int lateDays = this->rReturnDate.DayNumber() - this->GetDueDate().DayNumber();
    if (lateDays > 0)
    {
        double fine = lateDays * (1.0 - this->GetBorrower()->GetFineDiscountRate()) * static_cast<double>(IfFine);
        lateFine = static_cast<long long>(std::llround(fine));
    }

    this->SetTotalFine(lateFine + DamageFine * DamageNumber + LostFine * LostNumber);
    this->GetBorrower()->AddDebt(this->GetTotalFine());
}

void BorrowingSlip::ReaderReset()
{
    for (Book* book : this->lBorrowBooks)
    {
        book->ChangeStatus(BookStatus::Available);
    }
    this->SetStatus(SlipStatus::Draft);
    if (!this->lBorrowBooks.empty())
    {
        this->GetBorrower()->DecreaseBorrowAmount(static_cast<int>(this->lBorrowBooks.size()));
    }
    this->lBorrowBooks.clear();
}

void BorrowingSlip::LibrarianCancel()
{
    for (Book* book : this->lBorrowBooks)
    {
        book->ChangeStatus(BookStatus::Available);
    }
    this->SetStatus(SlipStatus::Cancelled);
    if (!this->lBorrowBooks.empty())
    {
        this->GetBorrower()->DecreaseBorrowAmount(static_cast<int>(this->lBorrowBooks.size()));
    }
}

std::string BorrowingSlip::StatusMessage() const
{
    if (this->GetStatus() == SlipStatus::WaitingForPickup)
    {
        return "Chờ nhận sách";
    }
    if (this->GetStatus() == SlipStatus::Borrowing)
    {
        return "Đang mượn";
    }
    if (this->GetStatus() == SlipStatus::Returned)
    {
        return "Đã trả";
    }
    if (this->GetStatus() == SlipStatus::Cancelled)
    {
        return "Đã hủy";
    }
    return "Đang tạo";
}

void BorrowingSlip::Output() const
{
    std::cout << "[ Mã phiếu ] : " << this->GetID() << std::endl;
    std::cout << "[ Độc giả ] : " << this->GetBorrower()->GetName() << " (" << this->GetBorrower()->GetID() << ")" << std::endl;
    std::cout << "[ Trạng thái ] : " << this->StatusMessage() << std::endl;
    if (this->GetStatus() == SlipStatus::Borrowing || this->GetStatus() == SlipStatus::Returned)
    {
        if (this->GetApprover() != nullptr)
        {
            std::cout << "[ Thủ thư giao ] : " << this->GetApprover()->GetName() << " (" << this->GetApprover()->GetID() << ")" << std::endl;
        }
        else
        {
            std::cout << "[ Thủ thư giao ] : (không còn trong hệ thống)" << std::endl;
        }
        std::cout << "[ Ngày mượn ] : " << this->GetBorrowDate().ToString() << std::endl;
        std::cout << "[ Hạn trả ] : " << this->GetDueDate().ToString() << std::endl;
    }
    if (this->GetStatus() == SlipStatus::Returned)
    {
        std::cout << "[ Ngày trả ] : " << this->GetReturnDate().ToString() << std::endl;
    }
    if (this->GetTotalFine() > 0)
    {
        std::cout << "[ Tổng tiền phạt ] : " << StringUtils::FormatNumber(this->GetTotalFine()) << " VNĐ" << std::endl;
    }
    std::cout << "[ Danh sách sách ] :" << std::endl;
    for (size_t i = 0; i < this->lBorrowBooks.size(); i++)
    {
        Book* book = this->lBorrowBooks[i];
        std::cout << "   - " << book->GetID() << " | " << book->GetName() << " | " << book->GetAuthor() << std::endl;
    }
}

BorrowingSlip& BorrowingSlip::operator+=(Book* book)
{
    for (Book* ExistingBook : this->lBorrowBooks)
    {
        if (ExistingBook->SameAs(book))
        {
            std::cout << "[TỪ CHỐI] Trong giỏ sách đã có một cuốn giống hệt cuốn [" << book->GetID() << "]!" << std::endl;
            return *this;
        }
    }

    if (book->CanBorrowBy(this->GetBorrower()))
    {
        this->lBorrowBooks.push_back(book);
        book->ChangeStatus(BookStatus::Reserved);
        this->GetBorrower()->IncreaseBorrowAmount(1);
    }

    return *this;
}

BorrowingSlip& BorrowingSlip::operator-=(int book_index)
{
    if (book_index - 1 < 0 || book_index - 1 >= static_cast<int>(this->lBorrowBooks.size()))
    {
        std::cout << "[LỖI] Số thứ tự không hợp lệ! Hủy tác vụ!" << std::endl;
        return *this;
    }
    this->lBorrowBooks[book_index - 1]->ChangeStatus(BookStatus::Available);
    this->lBorrowBooks.erase(this->lBorrowBooks.begin() + (book_index - 1));
    this->GetBorrower()->DecreaseBorrowAmount(1);
    return *this;
}

BorrowingSlip& operator+(BorrowingSlip& slip, Book* book)
{
    return slip += book;
}

BorrowingSlip& operator-(BorrowingSlip& slip, int book_index)
{
    return slip -= book_index;
}

std::string BorrowingSlip::ToCSV() const
{
    std::string approverId = "";
    std::string borrowDate = "";
    std::string dueDate = "";
    std::string returnDate = "";

    if (this->GetStatus() == SlipStatus::Borrowing || this->GetStatus() == SlipStatus::Returned)
    {
        if (this->GetApprover() != nullptr)
        {
            approverId = this->GetApprover()->GetID();
        }
        borrowDate = this->GetBorrowDate().ToString();
        dueDate = this->GetDueDate().ToString();
    }
    if (this->GetStatus() == SlipStatus::Returned)
    {
        returnDate = this->GetReturnDate().ToString();
    }

    std::string bookIds = "";
    for (size_t i = 0; i < this->lBorrowBooks.size(); i++)
    {
        if (i > 0)
        {
            bookIds += ",";
        }
        bookIds += this->lBorrowBooks[i]->GetID();
    }

    return this->GetID() + ";" + this->GetBorrower()->GetID() + ";" + approverId + ";" +
           SlipStatusToString(this->GetStatus()) + ";'" + borrowDate + "';'" + dueDate +
           "';'" + returnDate + "';" + std::to_string(this->GetTotalFine()) + ";" + bookIds;
}
