#ifndef WEB_WEB_JSON_H
#define WEB_WEB_JSON_H

// Giao diện web (tùy chọn): đổi đối tượng Domain thành JSON. Chỉ đọc, không sửa dữ liệu.

#include "domain/Library.h"

#include <string>
#include <utility>
#include <vector>

namespace WebJson {
    std::string FromDetails(const std::vector<std::pair<std::string, std::string>>& details);
    std::string FromBook(const Book& book);
    std::string FromReader(const Reader& reader);
    std::string FromSlip(const BorrowingSlip& slip);
    std::string FromEvent(long long number, const LibraryEvent& event);
}

#endif
