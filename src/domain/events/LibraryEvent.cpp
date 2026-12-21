// Phụ trách: TV6 (YC3 - Thông báo sự kiện nghiệp vụ)

#include "domain/events/LibraryEvent.h"

#include "domain/common/DomainUtils.h"

#include <stdexcept>

std::string ToString(LibraryEventType type)
{
    switch (type)
    {
        case LibraryEventType::SlipSubmitted:    return "SLIP_SUBMITTED";
        case LibraryEventType::SlipHandedOver:   return "SLIP_HANDED_OVER";
        case LibraryEventType::SlipReturned:     return "SLIP_RETURNED";
        case LibraryEventType::PenaltyCollected: return "PENALTY_COLLECTED";
        case LibraryEventType::SlipCancelled:    return "SLIP_CANCELLED";
    }
    throw std::invalid_argument("Loại sự kiện không xác định!");
}

LibraryEvent::LibraryEvent(LibraryEventType type,
                           const DateOnly& date,
                           const std::string& recipientId,
                           const std::string& referenceId,
                           long long amount)
    : eType(type),
      dDate(date),
      sRecipientId(DomainUtils::Trim(recipientId)),
      sReferenceId(DomainUtils::Trim(referenceId)),
      lAmount(amount)
{
    if (type < LibraryEventType::SlipSubmitted || type > LibraryEventType::SlipCancelled)
    {
        throw std::invalid_argument("Loại sự kiện không xác định!");
    }
    if (DomainUtils::IsNullOrWhiteSpace(recipientId))
    {
        throw std::invalid_argument("Mã người nhận thông báo không được để trống!");
    }
    if (DomainUtils::IsNullOrWhiteSpace(referenceId))
    {
        throw std::invalid_argument("Mã tham chiếu của sự kiện không được để trống!");
    }
    if (amount < 0)
    {
        throw std::invalid_argument("Số tiền của sự kiện không được âm!");
    }
}

bool LibraryEvent::operator==(const LibraryEvent& other) const
{
    return this->eType == other.eType &&
           this->dDate == other.dDate &&
           this->sRecipientId == other.sRecipientId &&
           this->sReferenceId == other.sReferenceId &&
           this->lAmount == other.lAmount;
}

bool LibraryEvent::operator!=(const LibraryEvent& other) const
{
    return !(*this == other);
}
