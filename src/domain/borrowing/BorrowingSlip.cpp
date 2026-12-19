// Phụ trách: TV1 (MC1 - Đối tượng luôn hợp lệ)

#include "domain/borrowing/BorrowingSlip.h"
#include "domain/Library.h"
#include "domain/books/Book.h"
#include "domain/common/DomainUtils.h"
#include "domain/people/Librarian.h"
#include "domain/people/Reader.h"

#include <cmath>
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

OperationResult BorrowingSlip::ValidateCanAddBook(const Book* book) const
{
    if (this->eStatus != SlipStatus::Draft)
    {
        return OperationResult::Fail("[LỖI] Chỉ có thể thêm sách khi phiếu đang ở trạng thái Draft!");
    }
    if (book == nullptr)
    {
        return OperationResult::Fail("[LỖI] Sách thêm vào giỏ không hợp lệ!");
    }

    for (const Book* existingBook : this->lBorrowBooks)
    {
        if (existingBook->SameAs(book))
        {
            return OperationResult::Fail(
                "[TỪ CHỐI] Trong giỏ sách đã có một cuốn giống hệt cuốn [" + book->GetID() + "]!"
            );
        }
    }

    OperationResult check = book->CanBorrowBy(*this->rBorrower);
    if (!check.success)
    {
        return check;
    }

    return OperationResult::Ok();
}

OperationResult BorrowingSlip::SendToLibrary(Library& lib, SlipStatus initStatus)
{
    if (this->eStatus != SlipStatus::Draft)
    {
        return OperationResult::Fail("[LỖI] Chỉ có thể gửi phiếu đang ở trạng thái Draft!");
    }
    if (this->lBorrowBooks.empty())
    {
        return OperationResult::Fail("[LỖI] Giỏ sách đang trống, không thể gửi phiếu!");
    }
    if (initStatus != SlipStatus::WaitingForPickup)
    {
        return OperationResult::Fail("[LỖI] Trạng thái gửi phiếu không hợp lệ!");
    }

    this->ClearUndoHistory();
    this->eStatus = initStatus;
    lib.AddSlip(shared_from_this());
    return OperationResult::Ok("[THÀNH CÔNG] Phiếu mượn #" + this->sID + " đã được gửi thành công!");
}

void BorrowingSlip::CompleteHandover(Librarian* approver, const IClock& clock)
{
    if (this->eStatus != SlipStatus::WaitingForPickup)
    {
        throw std::logic_error("Chỉ có thể bàn giao phiếu đang ở trạng thái chờ nhận sách!");
    }

    // Kiểm tra và gán thủ thư trực ca TRƯỚC khi thay đổi bất kỳ trạng thái nào (Strong Exception Safety).
    this->SetApprover(approver, clock);

    DateOnly today = clock.Today();
    this->rBorrowDate = today;
    this->rDueDate = today.AddDays(this->rBorrower->GetMaxBorrowPeriod());
    this->eStatus = SlipStatus::Borrowing;

    for (Book* book : this->lBorrowBooks)
    {
        book->ChangeStatus(BookStatus::Borrowed);
    }
}

void BorrowingSlip::ProcessReturn(int damageNumber, int lostNumber, const IClock& clock)
{
    if (this->eStatus != SlipStatus::Borrowing)
    {
        throw std::logic_error("Chỉ có thể tiếp nhận trả cho phiếu đang ở trạng thái Đang mượn!");
    }
    if (damageNumber < 0 || lostNumber < 0 ||
        damageNumber + lostNumber > static_cast<int>(this->lBorrowBooks.size()))
    {
        throw std::invalid_argument("Số lượng sách hư hỏng hoặc mất không hợp lệ!");
    }

    long long dailyOverdueFine = 0;
    for (const Book* book : this->lBorrowBooks)
    {
        dailyOverdueFine += book->GetOverdateFined();
    }

    DateOnly returnDate = clock.Today();
    long long lateFine = 0;
    int lateDays = returnDate.DayNumber() - this->rDueDate->DayNumber();
    if (lateDays > 0)
    {
        double fine = static_cast<double>(lateDays) *
                      (1.0 - this->rBorrower->GetFineDiscountRate()) *
                      static_cast<double>(dailyOverdueFine);
        lateFine = static_cast<long long>(std::llround(fine));
    }

    long long totalFine = lateFine + DamageFine * damageNumber + LostFine * lostNumber;

    this->rReturnDate = returnDate;
    this->eStatus = SlipStatus::Returned;
    this->lTotalFine = totalFine;

    if (!this->lBorrowBooks.empty())
    {
        this->rBorrower->DecreaseBorrowAmount(static_cast<int>(this->lBorrowBooks.size()));
    }
    this->rBorrower->AddDebt(this->lTotalFine);
}

void BorrowingSlip::LibrarianCancel()
{
    if (this->eStatus != SlipStatus::WaitingForPickup)
    {
        throw std::logic_error("Chỉ có thể hủy phiếu đang ở trạng thái chờ nhận sách!");
    }
    for (Book* book : this->lBorrowBooks)
    {
        book->ChangeStatus(BookStatus::Available);
    }
    this->eStatus = SlipStatus::Cancelled;
    if (!this->lBorrowBooks.empty())
    {
        this->rBorrower->DecreaseBorrowAmount(static_cast<int>(this->lBorrowBooks.size()));
    }
}

std::string BorrowingSlip::ToCSV() const
{
    std::string approverId;
    std::string borrowDate;
    std::string dueDate;
    std::string returnDate;

    if (this->eStatus == SlipStatus::Borrowing || this->eStatus == SlipStatus::Returned)
    {
        if (this->rApprover != nullptr)
        {
            approverId = this->rApprover->GetID();
        }
        borrowDate = this->GetBorrowDate().ToString();
        dueDate = this->GetDueDate().ToString();
    }
    if (this->eStatus == SlipStatus::Returned)
    {
        returnDate = this->GetReturnDate().ToString();
    }

    std::string bookIds;
    for (size_t i = 0; i < this->lBorrowBooks.size(); ++i)
    {
        if (i > 0) bookIds += ",";
        bookIds += this->lBorrowBooks[i]->GetID();
    }

    return this->sID + ";" + this->rBorrower->GetID() + ";" + approverId + ";" +
           SlipStatusToString(this->eStatus) + ";'" + borrowDate + "';'" + dueDate +
           "';'" + returnDate + "';" + std::to_string(this->lTotalFine) + ";" + bookIds;
}
