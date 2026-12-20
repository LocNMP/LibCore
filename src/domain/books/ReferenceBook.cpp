// Phụ trách: TV3

#include "domain/books/ReferenceBook.h"

// TODO(TV3): cài đặt ReferenceBook (prefix "RB", sách độc bản luôn từ chối mượn).
#include <stdexcept>

ReferenceBook::ReferenceBook(const std::string& id,
                             const std::string& name,
                             const std::string& author,
                             const DateOnly& publishDate,
                             const DateOnly& today,
                             const std::string& location,
                             BookStatus status,
                             const std::string& field,
                             RBClassify classify)
    : Book("RB", id, name, author, publishDate, today, location, status),
      sField(ValidateNonEmptyNoSemicolon(field, "Lĩnh vực của sách tra cứu không được để trống!")),
      eClassify(classify)
{
    if (classify < RBClassify::Unique || classify > RBClassify::Not_Unique)
    {
        throw std::invalid_argument("Phân loại truyền vào không hợp lệ!");
    }
}

long long ReferenceBook::GetOverdateFined() const
{
    return 20000;
}

OperationResult ReferenceBook::CanBorrowBy(const Reader& reader) const
{
    if (this->eClassify == RBClassify::Not_Unique)
    {
        return Book::CanBorrowBy(reader);
    }

    return OperationResult::Fail(
        "[TỪ CHỐI] Cuốn sách [" + this->GetID() +
        "] là sách độc bản, chỉ phục vụ đọc tại chỗ, không cho mượn về nhà!"
    );
}

std::string ReferenceBook::ClassifyMessage() const
{
    if (this->eClassify == RBClassify::Not_Unique)
    {
        return "Sách thường, có thể mượn về";
    }
    return "Sách độc bản, chỉ đọc tại chỗ trong thư viện";
}

std::string ReferenceBook::ToCSV() const
{
    return Book::ToCSV() + ";" + this->sField + ";" + RBClassifyToString(this->eClassify);
}

std::vector<std::string> ReferenceBook::GetSearchKeys() const
{
    std::vector<std::string> keys = Book::GetSearchKeys();
    keys.push_back(this->sField);
    return keys;
}

std::vector<std::pair<std::string, std::string>> ReferenceBook::GetDetails() const
{
    auto details = Book::GetDetails();
    details.emplace_back("Lĩnh vực nghiên cứu", this->sField);
    details.emplace_back("Phân loại", this->ClassifyMessage());
    return details;
}
