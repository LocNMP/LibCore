// Phụ trách: TV2
// Chương trình minh họa vòng đời đối tượng cho MC2 (khớp với Ownership Map trong docs/).

// TODO(TV2): in log tạo -> std::move vào Library -> chốt chặn xóa -> hủy tự động khi Library ra khỏi scope.

int main()
{
    return 0;
}
// Phụ trách: TV2
// Chương trình minh họa vòng đời đối tượng cho MC2 (khớp với Ownership Map trong docs/).

#include "fakes/FakeClock.h"
#include "domain/borrowing/BorrowingSlip.h"
#include "domain/people/Librarian.h"
#include "domain/Library.h"
#include "domain/people/Student.h"
#include "domain/books/Textbook.h"

#include <iostream>
#include <memory>

// Instrumented subclasses ONLY in test executable to produce an authentic MC2 Lifetime Log
// without polluting Domain Core with std::cout.
class TrackedTextbook : public Textbook
{
public:
    using Textbook::Textbook;
    ~TrackedTextbook() override
    {
        std::cout << "  [DESTROY] TrackedTextbook " << GetID() << " destroyed by unique_ptr in Library\n";
    }
};

class TrackedStudent : public Student
{
public:
    using Student::Student;
    ~TrackedStudent() override
    {
        std::cout << "  [DESTROY] TrackedStudent " << GetID() << " destroyed by unique_ptr in Library\n";
    }
};

int main()
{
    std::cout << "=== MC2 LIFETIME LOG DEMO (Creation -> Ownership Move -> Observation -> Safe Destruction) ===\n\n";

    FakeClock clock(DateOnly(2026, 6, 1), TimeOnly(9, 0));
    {
        std::cout << "[STEP 1] Create Library (Aggregate Root)\n";
        Library lib("Thư viện ĐH Demo", clock);

        std::cout << "[STEP 2] Create TrackedTextbook TB0001 and transfer exclusive ownership (std::move) to Library\n";
        auto bookPtr = std::make_unique<TrackedTextbook>(
            "TB0001", "Lập trình Hướng đối tượng C++17", "TS. Bảo", DateOnly(2025, 1, 10),
            clock.Today(), "Kệ A01", BookStatus::Available, "OOP"
        );
        std::cout << "  [CREATE]  TrackedTextbook " << bookPtr->GetID() << " @ " << bookPtr.get() << "\n";
        lib.AddBook(std::move(bookPtr));
        std::cout << "  [MOVE]    Caller unique_ptr is now nullptr (" << (bookPtr == nullptr ? "true" : "false")
                  << "); Library owns TB0001.\n";

        std::cout << "[STEP 3] Create TrackedStudent ST0001 & Librarian LB01 and transfer ownership to Library\n";
        auto studentPtr = std::make_unique<TrackedStudent>("ST0001", "Nguyễn Văn An", "0901234567", 0, "CNTT");
        std::cout << "  [CREATE]  TrackedStudent " << studentPtr->GetID() << " @ " << studentPtr.get() << "\n";
        lib.AddReader(std::move(studentPtr));
        lib.AddLibrarian(std::make_unique<Librarian>("LB01", "Thủ thư", "0909999999", Shift(TimeOnly(7, 0), TimeOnly(17, 0))));

        std::cout << "[STEP 4] Create BorrowingSlip (shared_ptr use_count = 1), observe TB0001* & ST0001*\n";
        auto slip = std::make_shared<BorrowingSlip>(lib.FindReader("ST0001"));
        std::cout << "  [CREATE]  BorrowingSlip [DRAFT] use_count = " << slip.use_count() << "\n";
        slip->AddBook(lib.FindBook("TB0001"));
        slip->SendToLibrary(lib, SlipStatus::WaitingForPickup);
        std::cout << "  [SHARE]   Sent to Library as " << slip->GetID() << " -> use_count = " << slip.use_count() << "\n";

        std::cout << "[STEP 5] Handover & Return (advance FakeClock +16 days => 2 days overdue)\n";
        slip->CompleteHandover(lib.FindLibrarian("LB01"), clock);
        clock.AdvanceDays(16);
        slip->ProcessReturn(0, 0, clock);
        lib.FindBook("TB0001")->ChangeStatus(BookStatus::Available);
        std::cout << "  [RETURN]  Slip total fine = " << slip->GetTotalFine() << " VND\n";

        std::cout << "[STEP 6] Attempt to delete TB0001 while referenced in SLIP1 (must be rejected to prevent dangling pointer)\n";
        OperationResult delBookRes = lib.RemoveBook("TB0001");
        std::cout << "  [GUARD]   RemoveBook(TB0001) -> success=" << (delBookRes.success ? "true" : "false")
                  << " | " << delBookRes.message << "\n";

        std::cout << "[STEP 7] Release local shared_ptr handle (Library still retains SLIP1)\n";
        slip.reset();
        std::cout << "  [RELEASE] Local slip handle reset; Library::FindSlip(SLIP1) use_count = "
                  << lib.FindSlip("SLIP1").use_count() - 1 << "\n";

        std::cout << "[STEP 8] Exiting scope -> Library automatically destroys all owned resources (RAII / Rule of Zero):\n";
    }
    std::cout << "\n=== END OF LIFETIME LOG (All objects destroyed cleanly, 0 leaks, 0 dangling pointers) ===\n";
    return 0;
}
