// Phụ trách: TV3

#include "domain/books/Book.h"

// TODO(TV3): cài đặt Book (validate ID/tên/năm xuất bản 1800..today, CanBorrowBy mặc định, ToCSV, GetSearchKeys, GetDetails).
#include "domain/people/Reader.h"

#include <stdexcept>

std::string Book::ValidateAndNormalizeID(const std::string& value, const std::string& prefix)
{
    if (DomainUtils::IsNullOrWhiteSpace(value))
    {
        throw std::invalid_argument("Mã sách không được để trống!");
    }
    if (DomainUtils::Contains(value, ';'))
    {
        throw std::invalid_argument("Không được dùng dấu ';' trong dữ liệu!");
    }

    std::string normalized = DomainUtils::Trim(DomainUtils::ToUpperUtf8(value));

    if (DomainUtils::StartsWith(normalized, prefix))
    {
        std::string suffix = normalized.substr(prefix.size());
        if (suffix.empty() || !DomainUtils::AllDigits(suffix))
        {
            throw std::invalid_argument("Hậu tố sau tiền tố '" + prefix + "' của mã sách chỉ có thể là số!");
        }
        return normalized;
    }

    if (!DomainUtils::AllDigits(normalized))
    {
        throw std::invalid_argument("Hậu tố sau tiền tố '" + prefix + "' của mã sách chỉ có thể là số!");
    }
    return prefix + normalized;
}

std::string Book::ValidateNonEmptyNoSemicolon(const std::string& value, const std::string& emptyError)
{
    if (DomainUtils::IsNullOrWhiteSpace(value))
    {
        throw std::invalid_argument(emptyError);
    }
    if (DomainUtils::Contains(value, ';'))
    {
        throw std::invalid_argument("Không được dùng dấu ';' trong dữ liệu!");
    }
    return value;
}

DateOnly Book::ValidatePublishDate(const DateOnly& value, const DateOnly& today)
{
    if (value.GetYear() < 1800 || value > today)
    {
        throw std::invalid_argument("Năm xuất bản không hợp lệ!");
    }
    return value;
}

Book::Book(const std::string& prefix,
           const std::string& id,
           const std::string& name,
           const std::string& author,
           const DateOnly& publishDate,
           const DateOnly& today,
           const std::string& location,
           BookStatus status)
    : sID(ValidateAndNormalizeID(id, prefix)),
      sName(ValidateNonEmptyNoSemicolon(name, "Tên sách không được để trống!")),
      sAuthor(ValidateNonEmptyNoSemicolon(author, "Tác giả không được để trống!")),
      rPublishDate(ValidatePublishDate(publishDate, today)),
      sLocation(ValidateNonEmptyNoSemicolon(location, "Vị trí sách không hợp lệ!")),
      eStatus(status)
{
    if (status < BookStatus::Available || status > BookStatus::Lost)
    {
        throw std::invalid_argument("Trạng thái truyền vào không hợp lệ!");
    }
}

std::string Book::GetStatusMessage() const
{
    switch (this->eStatus)
    {
        case BookStatus::Lost:      return "Bị mất";
        case BookStatus::Damaged:   return "Bị hỏng";
        case BookStatus::Borrowed:  return "Đã được mượn";
        case BookStatus::Reserved:  return "Đã được đặt trước";
        case BookStatus::Available: return "Còn trên kệ";
    }
    return "Còn trên kệ";
}

OperationResult Book::CanBorrowBy(const Reader& reader) const
{
    if (reader.GetTotalDebt() > 0)
    {
        return OperationResult::Fail(
            "[TỪ CHỐI] Độc giả " + reader.GetID() + " còn nợ " +
            DomainUtils::FormatNumber(reader.GetTotalDebt()) + " VNĐ tiền phạt, không thể mượn thêm!"
        );
    }
    if (reader.GetCurrBorrowAmount() >= reader.GetMaxBorrowAmount())
    {
        return OperationResult::Fail(
            "[TỪ CHỐI] Số sách độc giả " + reader.GetID() + " có thể mượn đã đạt tới giới hạn!"
        );
    }
    if (this->eStatus != BookStatus::Available)
    {
        return OperationResult::Fail(
            "[TỪ CHỐI] Cuốn sách [" + this->sID + "] hiện không có sẵn trên kệ (Trạng thái: " +
            this->GetStatusMessage() + ")!"
        );
    }
    return OperationResult::Ok();
}

bool Book::SameAs(const Book* other) const
{
    if (other == nullptr) return false;
    if (this->sName == other->sName && this->sAuthor == other->sAuthor) return true;
    return this->sID == other->sID;
}

void Book::UpdateLocation(const std::string& newLocation)
{
    this->sLocation = ValidateNonEmptyNoSemicolon(newLocation, "Vị trí sách không hợp lệ!");
}

void Book::ChangeStatus(BookStatus newStatus)
{
    if (newStatus < BookStatus::Available || newStatus > BookStatus::Lost)
    {
        throw std::invalid_argument("Trạng thái truyền vào không hợp lệ!");
    }
    this->eStatus = newStatus;
}

std::string Book::ToCSV() const
{
    return this->sID + ";" + this->sName + ";" + this->sAuthor +
           ";'" + this->rPublishDate.ToString() + "';" + this->sLocation + ";" +
           BookStatusToString(this->eStatus);
}

std::vector<std::string> Book::GetSearchKeys() const
{
    return { this->sID, this->sName, this->sAuthor, this->sLocation };
}

std::vector<std::pair<std::string, std::string>> Book::GetDetails() const
{
    return {
        { "Mã sách", this->sID },
        { "Tên sách", this->sName },
        { "Tên tác giả", this->sAuthor },
        { "Ngày phát hành", this->rPublishDate.ToString() },
        { "Vị trí đặt", this->sLocation },
        { "Trạng thái", this->GetStatusMessage() }
    };
}
