// Phụ trách: TV3

#include "domain/books/Textbook.h"
// TODO(TV3): cài đặt Textbook (prefix "TB", phạt quá hạn, CSV, chi tiết).
Textbook::Textbook(const std::string& id,
                   const std::string& name,
                   const std::string& author,
                   const DateOnly& publishDate,
                   const DateOnly& today,
                   const std::string& location,
                   BookStatus status,
                   const std::string& subject)
    : Book("TB", id, name, author, publishDate, today, location, status),
      sSubject(ValidateNonEmptyNoSemicolon(subject, "Môn học của giáo trình không được để trống!"))
{
}

long long Textbook::GetOverdateFined() const
{
    return 5000;
}

std::string Textbook::ToCSV() const
{
    return Book::ToCSV() + ";" + this->sSubject;
}

std::vector<std::string> Textbook::GetSearchKeys() const
{
    std::vector<std::string> keys = Book::GetSearchKeys();
    keys.push_back(this->sSubject);
    return keys;
}

std::vector<std::pair<std::string, std::string>> Textbook::GetDetails() const
{
    auto details = Book::GetDetails();
    details.emplace_back("Môn học", this->sSubject);
    return details;
}
