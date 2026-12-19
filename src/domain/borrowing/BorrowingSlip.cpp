// Phụ trách: TV1 (MC1 - Đối tượng luôn hợp lệ)

#include "domain/borrowing/BorrowingSlip.h"
#include "domain/books/Book.h"
#include "domain/common/DomainUtils.h"
#include "domain/people/Librarian.h"
#include "domain/people/Reader.h"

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
        throw std::logic_error("Phiếu mượn đã có mã định danh là " + this->sID + "!");
    }
    if (DomainUtils::IsNullOrWhiteSpace(value))
    {
        throw std::invalid_argument("Mã phiếu mượn không được để trống!");
    }

    std::string normalized = DomainUtils::Trim(DomainUtils::ToUpperUtf8(value));

    if (DomainUtils::StartsWith(normalized, "SLIP"))
    {
        std::string suffix = normalized.substr(4);
        if (suffix.empty() || !DomainUtils::AllDigits(suffix))
        {
            throw std::invalid_argument("Hậu tố sau tiền tố 'SLIP' của mã phiếu chỉ có thể là số!");
        }
        this->sID = normalized;
    }
    else
    {
        if (!DomainUtils::AllDigits(normalized))
        {
            throw std::invalid_argument("Hậu tố sau tiền tố 'SLIP' của mã phiếu chỉ có thể là số!");
        }
        this->sID = "SLIP" + normalized;
    }
}

void BorrowingSlip::SetApprover(Librarian* value, const IClock& clock)
{
    if (value == nullptr)
    {
        throw std::invalid_argument("Không thể xác định thủ thư tiến hành duyệt phiếu!");
    }
    if (!value->CheckOnDuty(clock))
    {
        throw std::invalid_argument("Thủ thư này không phải người đang trực ca lúc xác nhận phiếu!");
    }
    this->rApprover = value;
}

BorrowingSlip::BorrowingSlip(Reader* borrower)
    : rBorrower(borrower),
      eStatus(SlipStatus::Draft),
      lTotalFine(0)
{
    if (borrower == nullptr)
    {
        throw std::invalid_argument("Không thể xác định độc giả mượn sách tạo phiếu!");
    }
}

BorrowingSlip::BorrowingSlip(const std::string& id,
                             Reader* borrower,
                             Librarian* approver,
                             SlipStatus status,
                             const std::optional<DateOnly>& borrowDate,
                             const std::optional<DateOnly>& dueDate,
                             const std::optional<DateOnly>& returnDate,
                             long long totalFine,
                             const std::vector<Book*>& books)
    : sID(id),
      rBorrower(borrower),
      rApprover(approver),
      rBorrowDate(borrowDate),
      rDueDate(dueDate),
      rReturnDate(returnDate),
      lBorrowBooks(books),
      eStatus(status),
      lTotalFine(totalFine)
{
    if (DomainUtils::IsNullOrWhiteSpace(id))
    {
        throw std::invalid_argument("Mã phiếu mượn không được để trống!");
    }
    if (borrower == nullptr)
    {
        throw std::invalid_argument("Không thể xác định độc giả mượn sách tạo phiếu!");
    }
    if (status < SlipStatus::Draft || status > SlipStatus::Cancelled)
    {
        throw std::invalid_argument("Không chấp nhận trạng thái phiếu mượn không xác định!");
    }
    if (totalFine < 0)
    {
        throw std::invalid_argument("Tổng phạt của một phiếu mượn không thể âm!");
    }
    for (const Book* book : books)
    {
        if (book == nullptr)
        {
            throw std::invalid_argument("Danh sách tài liệu trong phiếu mượn chứa con trỏ rỗng!");
        }
    }
    if ((status == SlipStatus::Borrowing || status == SlipStatus::Returned) &&
        (!borrowDate.has_value() || !dueDate.has_value()))
    {
        throw std::invalid_argument("Phiếu đang mượn hoặc đã trả phải có ngày mượn và hạn trả!");
    }
    if (status == SlipStatus::Returned && !returnDate.has_value())
    {
        throw std::invalid_argument("Phiếu đã trả phải có ngày trả!");
    }
}

DateOnly BorrowingSlip::GetBorrowDate() const
{
    if ((this->eStatus != SlipStatus::Returned && this->eStatus != SlipStatus::Borrowing) ||
        !this->rBorrowDate.has_value())
    {
        throw std::logic_error("Phiếu mượn " + this->sID + " chưa được bàn giao nên chưa có ngày mượn!");
    }
    return this->rBorrowDate.value();
}

DateOnly BorrowingSlip::GetDueDate() const
{
    if ((this->eStatus != SlipStatus::Returned && this->eStatus != SlipStatus::Borrowing) ||
        !this->rDueDate.has_value())
    {
        throw std::logic_error("Phiếu mượn " + this->sID + " chưa được bàn giao nên chưa có hạn trả!");
    }
    return this->rDueDate.value();
}

DateOnly BorrowingSlip::GetReturnDate() const
{
    if (this->eStatus != SlipStatus::Returned || !this->rReturnDate.has_value())
    {
        throw std::logic_error("Phiếu mượn " + this->sID + " chưa được xử lý trả sách!");
    }
    return this->rReturnDate.value();
}

std::string BorrowingSlip::GetStatusMessage() const
{
    switch (this->eStatus)
    {
        case SlipStatus::WaitingForPickup: return "Chờ nhận sách";
        case SlipStatus::Borrowing:        return "Đang mượn";
        case SlipStatus::Returned:         return "Đã trả";
        case SlipStatus::Cancelled:        return "Đã hủy";
        case SlipStatus::Draft:            return "Đang tạo";
    }
    return "Đang tạo";
}

void BorrowingSlip::SetID(const std::string& id)
{
    if (this->sID == "[DRAFT]")
    {
        this->SetIDPrivate(id);
    }
}
