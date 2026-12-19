// Phụ trách: TV1 (MC1 - Đối tượng luôn hợp lệ)

#include "domain/common/StatusEnums.h"

#include <stdexcept>

std::string BookStatusToString(BookStatus status)
{
    switch (status)
    {
        case BookStatus::Available: return "Available";
        case BookStatus::Reserved:  return "Reserved";
        case BookStatus::Borrowed:  return "Borrowed";
        case BookStatus::Damaged:   return "Damaged";
        case BookStatus::Lost:      return "Lost";
    }
    throw std::invalid_argument("Trạng thái sách truyền vào không hợp lệ!");
}

BookStatus ParseBookStatus(const std::string& str)
{
    if (str == "Available") return BookStatus::Available;
    if (str == "Reserved")  return BookStatus::Reserved;
    if (str == "Borrowed")  return BookStatus::Borrowed;
    if (str == "Damaged")   return BookStatus::Damaged;
    if (str == "Lost")      return BookStatus::Lost;
    throw std::invalid_argument("Không thể phân tích BookStatus: " + str);
}

std::string RBClassifyToString(RBClassify classify)
{
    switch (classify)
    {
        case RBClassify::Unique:     return "Unique";
        case RBClassify::Not_Unique: return "Not_Unique";
    }
    throw std::invalid_argument("Phân loại sách tham khảo truyền vào không hợp lệ!");
}

RBClassify ParseRBClassify(const std::string& str)
{
    if (str == "Unique")     return RBClassify::Unique;
    if (str == "Not_Unique") return RBClassify::Not_Unique;
    throw std::invalid_argument("Không thể phân tích RBClassify: " + str);
}

std::string SlipStatusToString(SlipStatus status)
{
    switch (status)
    {
        case SlipStatus::Draft:            return "Draft";
        case SlipStatus::WaitingForPickup: return "WaitingForPickup";
        case SlipStatus::Borrowing:        return "Borrowing";
        case SlipStatus::Returned:         return "Returned";
        case SlipStatus::Cancelled:        return "Cancelled";
    }
    throw std::invalid_argument("Không chấp nhận trạng thái phiếu mượn không xác định!");
}

SlipStatus ParseSlipStatus(const std::string& str)
{
    if (str == "Draft")            return SlipStatus::Draft;
    if (str == "WaitingForPickup") return SlipStatus::WaitingForPickup;
    if (str == "Borrowing")        return SlipStatus::Borrowing;
    if (str == "Returned")         return SlipStatus::Returned;
    if (str == "Cancelled")        return SlipStatus::Cancelled;
    throw std::invalid_argument("Không thể phân tích SlipStatus: " + str);
}
