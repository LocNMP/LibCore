// Phụ trách: TV6

#include "TestFramework.h"
#include "TestSuites.h"

#include "domain/Library.h"
#include "domain/books/Textbook.h"
#include "domain/events/LibraryEvent.h"
#include "domain/people/Librarian.h"
#include "domain/people/Student.h"
#include "domain/time/Shift.h"
#include "fakes/FakeClock.h"
#include "fakes/FakeNotifier.h"

#include <memory>
#include <stdexcept>

namespace
{
    void Seed(Library& lib, const FakeClock& clock)
    {
        for (int i = 1; i <= 3; ++i)
        {
            const std::string id = "TB000" + std::to_string(i);
            lib.AddBook(std::make_unique<Textbook>(id, "Sách " + id, "Tác giả", DateOnly(2022, 1, 1),
                                                   clock.Today(), "A01", BookStatus::Available, "OOP"));
        }
        lib.AddReader(std::make_unique<Student>("ST0001", "Nguyễn An", "0901111111", 0, "CNTT"));
        lib.AddLibrarian(std::make_unique<Librarian>("LB01", "Thủ thư", "0903333333", Shift(TimeOnly(7, 0), TimeOnly(17, 0))));
    }

    std::shared_ptr<BorrowingSlip> Submit(Library& lib, const std::string& bookId)
    {
        auto slip = std::make_shared<BorrowingSlip>(lib.FindReader("ST0001"));
        slip->AddBook(lib.FindBook(bookId));
        slip->SendToLibrary(lib, SlipStatus::WaitingForPickup);
        return slip;
    }

    void TestLibraryEventValueObject()
    {
        const DateOnly d(2026, 3, 1);
        CHECK(ToString(LibraryEventType::SlipSubmitted) == "SLIP_SUBMITTED");
        CHECK(ToString(LibraryEventType::SlipHandedOver) == "SLIP_HANDED_OVER");
        CHECK(ToString(LibraryEventType::SlipReturned) == "SLIP_RETURNED");
        CHECK(ToString(LibraryEventType::PenaltyCollected) == "PENALTY_COLLECTED");
        CHECK(ToString(LibraryEventType::SlipCancelled) == "SLIP_CANCELLED");

        LibraryEvent a(LibraryEventType::SlipReturned, d, "ST0001", "SLIP1", 5000);
        LibraryEvent b(LibraryEventType::SlipReturned, d, "ST0001", "SLIP1", 5000);
        LibraryEvent c(LibraryEventType::SlipReturned, d, "ST0001", "SLIP1", 0);
        CHECK(a == b);
        CHECK(a != c);

        CHECK_THROWS(std::invalid_argument, LibraryEvent(LibraryEventType::SlipSubmitted, d, "  ", "SLIP1"));
        CHECK_THROWS(std::invalid_argument, LibraryEvent(LibraryEventType::SlipSubmitted, d, "ST0001", ""));
        CHECK_THROWS(std::invalid_argument, LibraryEvent(LibraryEventType::PenaltyCollected, d, "ST0001", "ST0001", -1));
    }

    void TestFiveEventsReachListener()
    {
        FakeClock clock(DateOnly(2026, 3, 1), TimeOnly(9, 0));
        FakeNotifier notifier;          // khai báo trước lib: sống lâu hơn lib
        Library lib("Thư viện Sự kiện", clock);
        Seed(lib, clock);
        lib.AddNotificationListener(&notifier);
        Librarian* lb = lib.FindLibrarian("LB01");

        // 1. SLIP_SUBMITTED
        auto slip1 = Submit(lib, "TB0001");
        CHECK(notifier.Count() == 1u);
        CHECK(notifier.Last() == LibraryEvent(LibraryEventType::SlipSubmitted, DateOnly(2026, 3, 1), "ST0001", "SLIP1"));

        // 2. SLIP_HANDED_OVER
        CHECK(lib.HandoverSlip("SLIP1", lb).success);
        CHECK(notifier.Last() == LibraryEvent(LibraryEventType::SlipHandedOver, DateOnly(2026, 3, 1), "ST0001", "SLIP1"));

        // 3. SLIP_RETURNED: quá hạn 2 ngày * 5.000 = 10.000, ghi đúng ngày nghiệp vụ theo FakeClock.
        clock.AdvanceDays(16);
        CHECK(lib.ReturnSlip("SLIP1", 0, 0).success);
        CHECK(notifier.Last() == LibraryEvent(LibraryEventType::SlipReturned, DateOnly(2026, 3, 17), "ST0001", "SLIP1", 10000));

        // 4. PENALTY_COLLECTED
        CHECK(lib.CollectPenalty("ST0001", 10000).success);
        CHECK(notifier.Last() == LibraryEvent(LibraryEventType::PenaltyCollected, DateOnly(2026, 3, 17), "ST0001", "ST0001", 10000));

        // 5. SLIP_CANCELLED
        auto slip2 = Submit(lib, "TB0002");
        CHECK(lib.CancelSlip(slip2->GetID()).success);
        CHECK(notifier.Last() == LibraryEvent(LibraryEventType::SlipCancelled, DateOnly(2026, 3, 17), "ST0001", "SLIP2"));
        CHECK(lib.FindBook("TB0002")->GetStatus() == BookStatus::Available);

        CHECK(notifier.Count() == 6u);   // 2 lần SUBMITTED + 4 sự kiện còn lại
        CHECK(notifier.CountOf(LibraryEventType::SlipSubmitted) == 2u);
    }

    void TestFailedOperationsEmitNothing()
    {
        FakeClock clock(DateOnly(2026, 3, 1), TimeOnly(9, 0));
        FakeNotifier notifier;
        Library lib("Thư viện Sự kiện", clock);
        Seed(lib, clock);
        lib.AddNotificationListener(&notifier);

        CHECK(!lib.HandoverSlip("SLIP99", lib.FindLibrarian("LB01")).success);   // không có phiếu
        CHECK(!lib.CollectPenalty("ST0001", 1000).success);                     // không nợ
        Submit(lib, "TB0001");
        notifier.Clear();

        clock.SetTime(TimeOnly(18, 0));                                          // ngoài ca
        CHECK(!lib.HandoverSlip("SLIP1", lib.FindLibrarian("LB01")).success);
        CHECK(!lib.ReturnSlip("SLIP1", 0, 0).success);                           // chưa bàn giao
        CHECK(notifier.Count() == 0u);
    }

    void TestRegistrationRules()
    {
        FakeClock clock(DateOnly(2026, 3, 1), TimeOnly(9, 0));
        FakeNotifier first;
        FakeNotifier second;
        Library lib("Thư viện Sự kiện", clock);
        Seed(lib, clock);

        lib.AddNotificationListener(&first);
        lib.AddNotificationListener(&first);     // trùng -> bỏ qua
        lib.AddNotificationListener(nullptr);    // nullptr -> bỏ qua
        lib.AddNotificationListener(&second);

        Submit(lib, "TB0001");
        CHECK(first.Count() == 1u);              // không nhận 2 lần
        CHECK(second.Count() == 1u);

        lib.RemoveNotificationListener(&first);
        Submit(lib, "TB0002");
        CHECK(first.Count() == 1u);              // đã gỡ -> không nhận nữa
        CHECK(second.Count() == 2u);

        lib.RemoveNotificationListener(&first);  // gỡ lần nữa không lỗi
        CHECK(second.Count() == 2u);
    }
}

void TestEventNotificationYC3()
{
    TestLibraryEventValueObject();
    TestFiveEventsReachListener();
    TestFailedOperationsEmitNothing();
    TestRegistrationRules();
}
