// Phụ trách: TV4

#include "domain/people/Lecturer.h"

namespace {
    // Chính sách Giảng viên đặt ở MỘT chỗ: constructor và GetIDPrefix() cùng dùng ID_PREFIX nên không thể lệch nhau.
    const char* const ID_PREFIX = "LT";
    const int MAX_BORROW_AMOUNT = 15;
    const int MAX_BORROW_PERIOD_DAYS = 45;
    const double FINE_DISCOUNT_RATE = 0.5;
}

Lecturer::Lecturer(const std::string& id,
                   const std::string& name,
                   const std::string& phone,
                   long long totalDebt,
                   const std::string& faculty)
    : Reader(ID_PREFIX, id, name, phone, totalDebt),
      sFaculty(ValidateNonEmptyNoSemicolon(faculty, "Khoa / Viện công tác của giảng viên không được để trống!")) {
}

std::string Lecturer::GetIDPrefix() const {
    return ID_PREFIX;
}

int Lecturer::GetMaxBorrowPeriod() const {
    return MAX_BORROW_PERIOD_DAYS;
}

int Lecturer::GetMaxBorrowAmount() const {
    return MAX_BORROW_AMOUNT;
}

double Lecturer::GetFineDiscountRate() const {
    return FINE_DISCOUNT_RATE;
}

bool Lecturer::IsEligibleForThesis(const std::string& thesisMajor) const {
    // Giảng viên được mượn mọi luận văn, không cần xét chuyên ngành.
    (void)thesisMajor;
    return true;
}

std::string Lecturer::ToCSV() const {
    return Reader::ToCSV() + ";" + this->sFaculty;
}

std::vector<std::pair<std::string, std::string>> Lecturer::GetDetails() const {
    std::vector<std::pair<std::string, std::string>> details = Reader::GetDetails();
    details.emplace_back("Khoa / Viện công tác", this->sFaculty);
    return details;
}
