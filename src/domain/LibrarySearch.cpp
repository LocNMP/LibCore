// Phụ trách: TV3 (MC3 - Hành vi nhiều biến thể)

#include "domain/Library.h"
#include "domain/common/DomainUtils.h"

std::vector<Book*> Library::SearchBook(const std::string& keyword) const
{
    if (DomainUtils::IsNullOrWhiteSpace(keyword))
    {
        return this->bookOrder;
    }

    std::vector<Book*> matchedBooks;
    std::string key = DomainUtils::ToUpperUtf8(DomainUtils::Trim(keyword));
    for (Book* book : this->bookOrder)
    {
        // Đa hình: mỗi loại sách tự quyết định bộ khóa tìm kiếm của mình (môn học, chuyên ngành, ...).
        std::vector<std::string> keys = book->GetSearchKeys();
        for (const std::string& k : keys)
        {
            if (!DomainUtils::IsNullOrWhiteSpace(k) &&
                DomainUtils::Contains(DomainUtils::ToUpperUtf8(DomainUtils::Trim(k)), key))
            {
                matchedBooks.push_back(book);
                break;
            }
        }
    }
    return matchedBooks;
}
