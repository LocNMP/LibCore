// Phụ trách: TV3

#include "domain/books/Thesis.h"
#include "domain/people/Reader.h"
// TODO(TV3): cài đặt Thesis (prefix "TH", CanBorrowBy theo chuyên ngành qua Reader::IsEligibleForThesis).
Thesis::Thesis(const std::string& id,
               const std::string& name,
               const std::string& author,
               const DateOnly& publishDate,
               const DateOnly& today,
               const std::string& location,
               BookStatus status,
               const std::string& major,
               const std::string& advisor,
               const std::string& degree)
    : Book("TH", id, name, author, publishDate, today, location, status),
      sMajor(ValidateNonEmptyNoSemicolon(major, "Chuyên ngành của luận văn không được để trống!")),
      sAdvisor(ValidateNonEmptyNoSemicolon(advisor, "Giảng viên hướng dẫn không được để trống!")),
      sDegree(ValidateNonEmptyNoSemicolon(degree, "Bậc đào tạo của luận văn không được để trống!"))
{
}

long long Thesis::GetOverdateFined() const
{
    return 25000;
}

OperationResult Thesis::CanBorrowBy(const Reader& reader) const
{
    OperationResult baseCheck = Book::CanBorrowBy(reader);
    if (!baseCheck.success) return baseCheck;

    if (!reader.IsEligibleForThesis(this->sMajor))
    {
        return OperationResult::Fail(
            "[TỪ CHỐI] Luận văn [" + this->GetID() +
            "] không thuộc chuyên ngành của sinh viên " + reader.GetID() + "!"
        );
    }

    return OperationResult::Ok();
}

std::string Thesis::ToCSV() const
{
    return Book::ToCSV() + ";" + this->sMajor + ";" + this->sAdvisor + ";" + this->sDegree;
}

std::vector<std::string> Thesis::GetSearchKeys() const
{
    std::vector<std::string> keys = Book::GetSearchKeys();
    keys.push_back(this->sMajor);
    keys.push_back(this->sAdvisor);
    keys.push_back(this->sDegree);
    return keys;
}

std::vector<std::pair<std::string, std::string>> Thesis::GetDetails() const
{
    auto details = Book::GetDetails();
    details.emplace_back("Chuyên ngành", this->sMajor);
    details.emplace_back("Giảng viên hướng dẫn", this->sAdvisor);
    details.emplace_back("Bậc đào tạo", this->sDegree);
    return details;
}
