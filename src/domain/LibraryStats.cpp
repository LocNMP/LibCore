// Phụ trách: TV5 (YC2 - Báo cáo vận hành)

#include "domain/Library.h"

#include <algorithm>

BookStats Library::GetBookStats() const
{
    BookStats stats;
    stats.total = static_cast<int>(this->bookOrder.size());
    for (const Book* b : this->bookOrder)
    {
        switch (b->GetStatus())
        {
            case BookStatus::Available: stats.available++; break;
            case BookStatus::Reserved:  stats.reserved++;  break;
            case BookStatus::Borrowed:  stats.borrowed++;  break;
            case BookStatus::Damaged:   stats.damaged++;   break;
            case BookStatus::Lost:      stats.lost++;      break;
        }
    }
    return stats;
}

std::vector<OverdueSlipInfo> Library::GetOverdueSlips() const
{
    std::vector<OverdueSlipInfo> result;
    DateOnly today = this->clock.Today();
    for (const auto& slip : this->lList_of_BorrowingSlip)
    {
        if (slip->GetStatus() == SlipStatus::Borrowing && slip->GetDueDate() < today)
        {
            int days = today.DayNumber() - slip->GetDueDate().DayNumber();
            result.push_back(OverdueSlipInfo{ slip, days });
        }
    }
    return result;
}

std::vector<Reader*> Library::GetDebtorsSorted() const
{
    std::vector<Reader*> debtors;
    for (Reader* r : this->readerOrder)
    {
        if (r->GetTotalDebt() > 0)
        {
            debtors.push_back(r);
        }
    }
    // stable_sort: hai độc giả nợ bằng nhau giữ nguyên thứ tự đăng ký, báo cáo ổn định giữa các lần chạy.
    std::stable_sort(debtors.begin(), debtors.end(), [](const Reader* a, const Reader* b) {
        return a->GetTotalDebt() > b->GetTotalDebt();
    });
    return debtors;
}

OperationResult Library::AuthenticateLibrarian(const std::string& id, Librarian*& outLibrarian) const
{
    outLibrarian = nullptr;
    Librarian* librarian = this->FindLibrarian(id);
    if (librarian == nullptr)
    {
        return OperationResult::Fail("[LỖI] Không tìm thấy thủ thư có mã [" + id + "]! Đăng nhập thất bại.");
    }
    if (!librarian->CheckOnDuty(this->clock))
    {
        return OperationResult::Fail(
            "[TỪ CHỐI] Thủ thư [" + librarian->GetID() + "] không nằm trong ca trực hiện tại (Ca trực: " +
            librarian->GetWorkShift().GetShiftInfo() + ")!\n" +
            "[HỆ THỐNG] Chỉ được đăng nhập trong đúng khung giờ ca trực. Đăng nhập thất bại."
        );
    }
    outLibrarian = librarian;
    return OperationResult::Ok();
}
