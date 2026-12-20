// Phụ trách: TV6

#include "domain/Library.h"

#include <algorithm>
#include <exception>
#include <memory>
#include <string>

void Library::AddNotificationListener(INotificationListener* listener)
{
    if (listener == nullptr)
    {
        return;
    }

    auto it = std::find(this->listeners.begin(), this->listeners.end(), listener);
    if (it == this->listeners.end())
    {
        this->listeners.push_back(listener);
    }
}

void Library::RemoveNotificationListener(INotificationListener* listener)
{
    if (listener == nullptr)
    {
        return;
    }

    this->listeners.erase(
        std::remove(this->listeners.begin(), this->listeners.end(), listener),
        this->listeners.end()
    );
}

void Library::NotifyEvent(const LibraryEvent& event) const
{
    for (INotificationListener* listener : this->listeners)
    {
        if (listener != nullptr)
        {
            listener->OnEvent(event);
        }
    }
}

OperationResult Library::HandoverSlip(const std::string& slipId, Librarian* approver)
{
    std::shared_ptr<BorrowingSlip> slip = nullptr;
    for (const auto& s : this->lList_of_BorrowingSlip)
    {
        if (s != nullptr && s->GetID() == slipId)
        {
            slip = s;
            break;
        }
    }

    if (slip == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy phiếu mượn [" + slipId + "]!");
    }

    try
    {
        slip->CompleteHandover(approver, this->clock);
    }
    catch (const std::exception& ex)
    {
        return OperationResult::Fail(std::string("[TỪ CHỐI] ") + ex.what());
    }

    LibraryEvent event(
        LibraryEventType::SlipHandedOver,
        this->clock.Today(),
        slip->GetBorrower()->GetID(),
        slip->GetID(),
        0
    );
    this->NotifyEvent(event);

    return OperationResult::Ok("[THÀNH CÔNG] Đã bàn giao phiếu #" + slip->GetID() + "!");
}

OperationResult Library::ReturnSlip(const std::string& slipId, int damagedCount, int lostCount)
{
    std::shared_ptr<BorrowingSlip> slip = nullptr;
    for (const auto& s : this->lList_of_BorrowingSlip)
    {
        if (s != nullptr && s->GetID() == slipId)
        {
            slip = s;
            break;
        }
    }

    if (slip == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy phiếu mượn [" + slipId + "]!");
    }

    try
    {
        slip->ProcessReturn(damagedCount, lostCount, this->clock);
    }
    catch (const std::exception& ex)
    {
        return OperationResult::Fail(std::string("[LỖI] ") + ex.what());
    }

    LibraryEvent event(
        LibraryEventType::SlipReturned,
        this->clock.Today(),
        slip->GetBorrower()->GetID(),
        slip->GetID(),
        slip->GetTotalFine()
    );
    this->NotifyEvent(event);

    return OperationResult::Ok("[THÀNH CÔNG] Đã tiếp nhận trả sách cho phiếu #" + slip->GetID() + "!");
}

OperationResult Library::CancelSlip(const std::string& slipId)
{
    std::shared_ptr<BorrowingSlip> slip = nullptr;
    for (const auto& s : this->lList_of_BorrowingSlip)
    {
        if (s != nullptr && s->GetID() == slipId)
        {
            slip = s;
            break;
        }
    }

    if (slip == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy phiếu mượn [" + slipId + "]!");
    }

    try
    {
        slip->LibrarianCancel();
    }
    catch (const std::exception& ex)
    {
        return OperationResult::Fail(std::string("[TỪ CHỐI] ") + ex.what());
    }

    LibraryEvent event(
        LibraryEventType::SlipCancelled,
        this->clock.Today(),
        slip->GetBorrower()->GetID(),
        slip->GetID(),
        0
    );
    this->NotifyEvent(event);

    return OperationResult::Ok("[THÀNH CÔNG] Đã hủy phiếu #" + slip->GetID() + "!");
}
