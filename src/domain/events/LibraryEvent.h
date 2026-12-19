#ifndef DOMAIN_EVENTS_LIBRARY_EVENT_H
#define DOMAIN_EVENTS_LIBRARY_EVENT_H

// Phụ trách: TV6 (YC3 - Thông báo sự kiện nghiệp vụ)

#include "domain/time/DateTime.h"

#include <string>

// 5 mốc nghiệp vụ cần thông báo.
enum class LibraryEventType
{
    SlipSubmitted,      // SLIP_SUBMITTED    - độc giả gửi phiếu đặt trước
    SlipHandedOver,     // SLIP_HANDED_OVER  - thủ thư bàn giao sách
    SlipReturned,       // SLIP_RETURNED     - xử lý trả sách / ghi phạt
    PenaltyCollected,   // PENALTY_COLLECTED - thu tiền phạt
    SlipCancelled       // SLIP_CANCELLED    - hủy phiếu
};

// Trả về tên chuẩn dạng "SLIP_SUBMITTED", ... để hiển thị và kiểm thử.
std::string ToString(LibraryEventType type);

// Value Object mô tả một sự kiện nghiệp vụ đã xảy ra (không có định danh riêng, so sánh theo giá trị).
// Invariant:
//   - sRecipientId (mã độc giả nhận thông báo) is non-blank
//   - sReferenceId (mã phiếu, hoặc mã độc giả với PENALTY_COLLECTED) is non-blank
//   - lAmount >= 0 (số tiền phạt ghi nhận / thu; 0 nếu sự kiện không liên quan tiền)
class LibraryEvent
{
private:
    LibraryEventType eType;
    DateOnly dDate;
    std::string sRecipientId;
    std::string sReferenceId;
    long long lAmount;

public:
    LibraryEvent(LibraryEventType type,
                 const DateOnly& date,
                 const std::string& recipientId,
                 const std::string& referenceId,
                 long long amount = 0);

    LibraryEventType GetType() const { return this->eType; }
    DateOnly GetDate() const { return this->dDate; }
    std::string GetRecipientId() const { return this->sRecipientId; }
    std::string GetReferenceId() const { return this->sReferenceId; }
    long long GetAmount() const { return this->lAmount; }

    bool operator==(const LibraryEvent& other) const;
    bool operator!=(const LibraryEvent& other) const;
};

#endif
