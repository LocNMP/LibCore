// Phụ trách: TV4

#include "domain/people/Student.h"

#include "domain/common/DomainUtils.h"

namespace {
    // Chính sách Sinh viên đặt ở MỘT chỗ: constructor và GetIDPrefix() cùng dùng ID_PREFIX nên không thể lệch nhau.
    const char* const ID_PREFIX = "ST";
    const int MAX_BORROW_AMOUNT = 5;
    const int MAX_BORROW_PERIOD_DAYS = 14;
}

Student::Student(const std::string& id,
                 const std::string& name,
                 const std::string& phone,
                 long long totalDebt,
                 const std::string& major)
    : Reader(ID_PREFIX, id, name, phone, totalDebt),
      sMajor(ValidateNonEmptyNoSemicolon(major, "Chuyên ngành của sinh viên không được để trống!")) {
}

std::string Student::GetIDPrefix() const {
    return ID_PREFIX;
}

int Student::GetMaxBorrowPeriod() const {
    return MAX_BORROW_PERIOD_DAYS;
}

int Student::GetMaxBorrowAmount() const {
    return MAX_BORROW_AMOUNT;
}

bool Student::IsEligibleForThesis(const std::string& thesisMajor) const {
    // So khớp không phân biệt hoa/thường, bỏ khoảng trắng hai đầu.
    return DomainUtils::ToUpperUtf8(DomainUtils::Trim(this->sMajor)) ==
           DomainUtils::ToUpperUtf8(DomainUtils::Trim(thesisMajor));
}

std::string Student::ToCSV() const {
    return Reader::ToCSV() + ";" + this->sMajor;
}

std::vector<std::pair<std::string, std::string>> Student::GetDetails() const {
    std::vector<std::pair<std::string, std::string>> details = Reader::GetDetails();
    details.emplace_back("Chuyên ngành", this->sMajor);
    return details;
}
