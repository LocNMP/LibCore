// Phụ trách: TV4

#include "domain/people/Person.h"

#include "domain/common/DomainUtils.h"

#include <stdexcept>

namespace {
    const char* const SEMICOLON_ERROR = "Không được dùng dấu ';' trong dữ liệu!";
    const std::string::size_type PHONE_NUMBER_LENGTH = 10;
}

std::string Person::ValidateNonEmptyNoSemicolon(const std::string& value, const std::string& emptyError) {
    if (DomainUtils::IsNullOrWhiteSpace(value)) {
        throw std::invalid_argument(emptyError);
    }
    if (DomainUtils::Contains(value, ';')) {
        throw std::invalid_argument(SEMICOLON_ERROR);
    }
    return DomainUtils::Trim(value);
}

std::string Person::ValidatePhoneNumber(const std::string& value) {
    if (DomainUtils::IsNullOrWhiteSpace(value)) {
        throw std::invalid_argument("Số điện thoại của một người không được để trống!");
    }
    if (DomainUtils::Contains(value, ';')) {
        throw std::invalid_argument(SEMICOLON_ERROR);
    }

    const std::string phone = DomainUtils::Trim(value);
    if (phone.size() != PHONE_NUMBER_LENGTH || !DomainUtils::AllDigits(phone)) {
        throw std::invalid_argument("Định dạng số điện thoại không hợp lệ!");
    }
    return phone;
}

std::string Person::ValidateAndNormalizeID(const std::string& value, const std::string& prefix) {
    if (DomainUtils::IsNullOrWhiteSpace(value)) {
        throw std::invalid_argument("Mã định danh cá nhân không được để trống!");
    }
    if (DomainUtils::Contains(value, ';')) {
        throw std::invalid_argument(SEMICOLON_ERROR);
    }

    const std::string normalized = DomainUtils::ToUpperUtf8(DomainUtils::Trim(value));
    const std::string suffixError =
        "Hậu tố sau tiền tố '" + prefix + "' của mã định danh cá nhân chỉ có thể là số!";

    // Trường hợp 1: người dùng đã gõ kèm tiền tố, ví dụ "ST12".
    if (DomainUtils::StartsWith(normalized, prefix)) {
        const std::string suffix = normalized.substr(prefix.size());
        if (suffix.empty() || !DomainUtils::AllDigits(suffix)) {
            throw std::invalid_argument(suffixError);
        }
        return normalized;
    }

    // Trường hợp 2: người dùng chỉ gõ phần số, ví dụ "7" -> tự thêm tiền tố.
    if (!DomainUtils::AllDigits(normalized)) {
        throw std::invalid_argument(suffixError);
    }
    return prefix + normalized;
}

Person::Person(const std::string& prefix,
               const std::string& id,
               const std::string& name,
               const std::string& phoneNumber)
    : sID(ValidateAndNormalizeID(id, prefix)),
      sName(ValidateNonEmptyNoSemicolon(name, "Tên của một người không được để trống!")),
      sPhoneNumber(ValidatePhoneNumber(phoneNumber)) {
}

void Person::UpdatePhoneNumber(const std::string& newPhoneNumber) {
    // Kiểm tra xong mới gán: nếu ValidatePhoneNumber ném thì sPhoneNumber chưa bị đụng tới.
    this->sPhoneNumber = ValidatePhoneNumber(newPhoneNumber);
}

std::string Person::ToCSV() const {
    return this->sID + ";" + this->sName + ";" + this->sPhoneNumber;
}

std::vector<std::pair<std::string, std::string>> Person::GetDetails() const {
    return {
        { "Mã định danh", this->sID },
        { "Họ tên", this->sName },
        { "Số điện thoại", this->sPhoneNumber }
    };
}
