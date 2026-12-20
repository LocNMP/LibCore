// Phụ trách: TV1 (MC1 - chốt chặn quản trị kho & thu phạt)

#include "domain/Library.h"
#include "domain/common/DomainUtils.h"
#include "domain/events/LibraryEvent.h"

#include <stdexcept>
#include <string>

OperationResult Library::ChangeBookStatus(const std::string& id, BookStatus newStatus)
{
    Book* book = this->FindBook(id);
    if (book == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy sách " + id + "!");
    }
    if (book->GetStatus() == BookStatus::Reserved || book->GetStatus() == BookStatus::Borrowed)
    {
        return OperationResult::Fail(
            "[TỪ CHỐI] Sách [" + book->GetID() +
            "] đang được đặt trước hoặc đang mượn, hãy xử lý qua phiếu mượn!"
        );
    }
    if (newStatus == BookStatus::Reserved || newStatus == BookStatus::Borrowed)
    {
        return OperationResult::Fail(
            "[TỪ CHỐI] Không thể gán trực tiếp trạng thái Đặt trước / Đang mượn ngoài quy trình phiếu mượn!"
        );
    }

    try
    {
        book->ChangeStatus(newStatus);
    }
    catch (const std::invalid_argument& ex)
    {
        return OperationResult::Fail(std::string("[LỖI] ") + ex.what());
    }
    return OperationResult::Ok("[THÀNH CÔNG] Đã cập nhật trạng thái sách [" + book->GetID() + "]!");
}

OperationResult Library::UpdateBookLocation(const std::string& id, const std::string& newLocation)
{
    Book* book = this->FindBook(id);
    if (book == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy sách " + id + "!");
    }

    try
    {
        book->UpdateLocation(newLocation);
    }
    catch (const std::invalid_argument& ex)
    {
        return OperationResult::Fail(std::string("[LỖI] ") + ex.what() + " Chuyển đổi vị trí thất bại!");
    }

    return OperationResult::Ok(
        "[CHUYỂN ĐỔI] Đã chuyển " + book->GetID() + " - " + book->GetName() + " tới " + newLocation
    );
}

OperationResult Library::UpdateReaderPhone(const std::string& id, const std::string& newPhone)
{
    Reader* reader = this->FindReader(id);
    if (reader == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy độc giả " + id + "!");
    }

    try
    {
        reader->UpdatePhoneNumber(newPhone);
    }
    catch (const std::invalid_argument& ex)
    {
        return OperationResult::Fail(std::string("[LỖI] ") + ex.what());
    }

    return OperationResult::Ok("[THÀNH CÔNG] Đã cập nhật số điện thoại cho độc giả [" + reader->GetID() + "]!");
}

OperationResult Library::CollectPenalty(const std::string& readerId, long long amount)
{
    Reader* reader = this->FindReader(readerId);
    if (reader == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy độc giả " + readerId + "!");
    }
    if (amount <= 0)
    {
        return OperationResult::Fail("[TỪ CHỐI] Số tiền thu phạt phải lớn hơn 0!");
    }
    if (amount > reader->GetTotalDebt())
    {
        return OperationResult::Fail(
            "[TỪ CHỐI] Số tiền thu vượt quá số nợ hiện tại (" +
            DomainUtils::FormatNumber(reader->GetTotalDebt()) + " VNĐ)!"
        );
    }

    try
    {
        reader->PayDebt(amount);
    }
    catch (const std::invalid_argument& ex)
    {
        return OperationResult::Fail(std::string("[LỖI] ") + ex.what());
    }

    this->NotifyEvent(LibraryEvent(
        LibraryEventType::PenaltyCollected,
        this->clock.Today(),
        reader->GetID(),
        reader->GetID(),
        amount
    ));

    return OperationResult::Ok(
        "[THÀNH CÔNG] Đã thu " + DomainUtils::FormatNumber(amount) + " VNĐ tiền phạt!\n" +
        "[HỆ THỐNG] Số nợ còn lại: " + DomainUtils::FormatNumber(reader->GetTotalDebt()) + " VNĐ"
    );
}
