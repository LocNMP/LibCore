// Phụ trách: TV4

#include "domain/people/Reader.h"

#include "domain/common/DomainUtils.h"

#include <stdexcept>

namespace {
    const char* const BORROW_AMOUNT_ERROR = "Số sách đang mượn không hợp lệ (âm hoặc vượt hạn mức)!";
}

Reader::Reader(const std::string& prefix,
               const std::string& id,
               const std::string& name,
               const std::string& phoneNumber,
               long long totalDebt)
    : Person(prefix, id, name, phoneNumber),
      iCurrBorrowAmount(0),
      lTotalDebt(totalDebt) {
    if (totalDebt < 0) {
        throw std::invalid_argument("Tổng nợ không được âm!");
    }
}

void Reader::AddDebt(long long amount) {
    if (amount < 0) {
        throw std::invalid_argument("Số tiền phạt phải lớn hơn hoặc bằng 0!");
    }
    this->lTotalDebt += amount;
}

void Reader::PayDebt(long long amount) {
    if (amount < 0) {
        throw std::invalid_argument("Số tiền nộp không được âm!");
    }
    if (amount > this->lTotalDebt) {
        throw std::invalid_argument("Số tiền nộp không được lớn hơn số nợ hiện tại (" +
                                    DomainUtils::FormatNumber(this->lTotalDebt) + " VNĐ)!");
    }
    this->lTotalDebt -= amount;
}

void Reader::IncreaseBorrowAmount(int count) {
    // So sánh với "chỗ còn trống" thay vì cộng trước rồi so, để không tràn số int khi count rất lớn.
    const int remaining = this->GetMaxBorrowAmount() - this->iCurrBorrowAmount;
    if (count < 0 || count > remaining) {
        throw std::invalid_argument(BORROW_AMOUNT_ERROR);
    }
    this->iCurrBorrowAmount += count;
}

void Reader::DecreaseBorrowAmount(int count) {
    if (count <= 0) {
        throw std::invalid_argument("Số lượng phải lớn hơn 0!");
    }
    if (count > this->iCurrBorrowAmount) {
        throw std::invalid_argument(BORROW_AMOUNT_ERROR);
    }
    this->iCurrBorrowAmount -= count;
}

bool Reader::CanBorrow() const {
    // GetMaxBorrowAmount() là hàm ảo: Student trả 5, Lecturer trả 15.
    return this->lTotalDebt == 0 && this->iCurrBorrowAmount < this->GetMaxBorrowAmount();
}

double Reader::GetFineDiscountRate() const {
    return 0.0;
}

bool Reader::IsEligibleForThesis(const std::string& thesisMajor) const {
    (void)thesisMajor;
    return true;
}

std::string Reader::ToCSV() const {
    return Person::ToCSV() + ";" + std::to_string(this->lTotalDebt);
}

std::vector<std::pair<std::string, std::string>> Reader::GetDetails() const {
    std::vector<std::pair<std::string, std::string>> details = Person::GetDetails();
    details.emplace_back("Hạn mượn tối đa", std::to_string(this->GetMaxBorrowPeriod()) + " ngày");
    details.emplace_back("Số sách đang giữ",
                         std::to_string(this->iCurrBorrowAmount) + "/" + std::to_string(this->GetMaxBorrowAmount()));
    details.emplace_back("Tổng nợ phạt hiện tại", DomainUtils::FormatNumber(this->lTotalDebt) + " VNĐ");
    return details;
}
