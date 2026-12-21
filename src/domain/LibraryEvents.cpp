// Phụ trách: TV6 (YC3 - Thông báo sự kiện nghiệp vụ)

#include "domain/Library.h"
#include "domain/common/DomainUtils.h"
#include "domain/events/LibraryEvent.h"

#include <algorithm>
#include <stdexcept>

void Library::AddNotificationListener(INotificationListener* listener)
{
    if (listener == nullptr) return;
    if (std::find(this->listeners.begin(), this->listeners.end(), listener) != this->listeners.end()) return;
    this->listeners.push_back(listener);
}

void Library::RemoveNotificationListener(INotificationListener* listener)
{
    this->listeners.erase(std::remove(this->listeners.begin(), this->listeners.end(), listener), this->listeners.end());
}

void Library::NotifyEvent(const LibraryEvent& event) const
{
    // Duyệt trên bản sao: listener gỡ đăng ký ngay trong OnEvent cũng không làm hỏng vòng lặp.
    const std::vector<INotificationListener*> snapshot = this->listeners;
    for (INotificationListener* listener : snapshot)
    {
        listener->OnEvent(event);
    }
}

OperationResult Library::HandoverSlip(const std::string& slipId, Librarian* approver)
{
    std::shared_ptr<BorrowingSlip> slip = this->FindSlip(slipId);
    if (slip == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy phiếu mượn có mã [" + slipId + "]!");
    }

    try
    {
        slip->CompleteHandover(approver, this->clock);
    }
    catch (const std::exception& ex)
    {
        return OperationResult::Fail(std::string("[LỖI] ") + ex.what());
    }

    this->NotifyEvent(LibraryEvent(
        LibraryEventType::SlipHandedOver,
        this->clock.Today(),
        slip->GetBorrower()->GetID(),
        slip->GetID()
    ));

    return OperationResult::Ok(
        "[THÀNH CÔNG] Đã bàn giao phiếu #" + slip->GetID() +
        ". Hạn trả: " + slip->GetDueDate().ToString()
    );
}

OperationResult Library::ReturnSlip(const std::string& slipId, int damagedCount, int lostCount)
{
    std::shared_ptr<BorrowingSlip> slip = this->FindSlip(slipId);
    if (slip == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy phiếu mượn có mã [" + slipId + "]!");
    }

    try
    {
        slip->ProcessReturn(damagedCount, lostCount, this->clock);
    }
    catch (const std::exception& ex)
    {
        return OperationResult::Fail(std::string("[LỖI] ") + ex.what());
    }

    this->NotifyEvent(LibraryEvent(
        LibraryEventType::SlipReturned,
        this->clock.Today(),
        slip->GetBorrower()->GetID(),
        slip->GetID(),
        slip->GetTotalFine()
    ));

    return OperationResult::Ok(
        "[THÀNH CÔNG] Đã tiếp nhận trả phiếu #" + slip->GetID() +
        ". Tổng phạt ghi nhận: " + DomainUtils::FormatNumber(slip->GetTotalFine()) + " VNĐ"
    );
}

OperationResult Library::CancelSlip(const std::string& slipId)
{
    std::shared_ptr<BorrowingSlip> slip = this->FindSlip(slipId);
    if (slip == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy phiếu mượn có mã [" + slipId + "]!");
    }

    try
    {
        slip->LibrarianCancel();
    }
    catch (const std::exception& ex)
    {
        return OperationResult::Fail(std::string("[LỖI] ") + ex.what());
    }

    this->NotifyEvent(LibraryEvent(
        LibraryEventType::SlipCancelled,
        this->clock.Today(),
        slip->GetBorrower()->GetID(),
        slip->GetID()
    ));

    return OperationResult::Ok("[THÀNH CÔNG] Đã hủy phiếu #" + slip->GetID() + ", sách đã được trả về kệ.");
}
