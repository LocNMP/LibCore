#ifndef DOMAIN_COMMON_STATUS_ENUMS_H
#define DOMAIN_COMMON_STATUS_ENUMS_H

// Phụ trách: TV2
// Các giá trị enum là hợp đồng chung (CSV, UI, test đều dùng) -> KHÔNG đổi tên/thứ tự khi chưa báo cả nhóm.

#include <string>

enum class BookStatus
{
    Available = 0,
    Reserved = 1,
    Borrowed = 2,
    Damaged = 3,
    Lost = 4
};

enum class RBClassify
{
    Unique = 0,
    Not_Unique = 1
};

enum class SlipStatus
{
    Draft = 0,
    WaitingForPickup = 1,
    Borrowing = 2,
    Returned = 3,
    Cancelled = 4
};

// Chuyển đổi enum <-> chuỗi (dùng cho CSV & hiển thị). Ném std::invalid_argument nếu không hợp lệ.
std::string BookStatusToString(BookStatus status);
BookStatus ParseBookStatus(const std::string& str);

std::string RBClassifyToString(RBClassify classify);
RBClassify ParseRBClassify(const std::string& str);

std::string SlipStatusToString(SlipStatus status);
SlipStatus ParseSlipStatus(const std::string& str);

#endif
