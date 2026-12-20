// Phụ trách: TV6

#include "TestFramework.h"
#include "TestSuites.h"

#include "domain/Library.h"
#include "domain/books/Textbook.h"
#include "domain/borrowing/BorrowingSlip.h"
#include "domain/events/LibraryEvent.h"
#include "domain/people/Librarian.h"
#include "domain/people/Student.h"
#include "domain/ports/IClock.h"
#include "domain/time/Shift.h"
#include "fakes/FakeNotifier.h"

#include <memory>
#include <stdexcept>
#include <string>

namespace
{
    class FixedClock : public IClock
    {
    private:
        DateOnly today;
        TimeOnly now;

    public:
        explicit FixedClock(const DateOnly& date, const TimeOnly& time = TimeOnly(9, 0))
            : today(date), now(time)
        {
        }

        DateOnly Today() const override
        {
            return this->today;
        }

        TimeOnly Now() const override
        {
            return this->now;
        }
    };

    void TestLibraryEventInvariants()
    {
        DateOnly d(2026, 5, 10);
        LibraryEvent e1(LibraryEventType::SlipSubmitted, d, " ST01 ", " SLIP01 ", 0);
        CHECK(e1.GetRecipientId() == "ST01");
        CHECK(e1.GetReferenceId() == "SLIP01");
        CHECK(e1.GetAmount() == 0);

        CHECK_THROWS(std::invalid_argument, LibraryEvent(LibraryEventType::SlipSubmitted, d, "   ", "SLIP01", 0));
        CHECK_THROWS(std::invalid_argument, LibraryEvent(LibraryEventType::SlipSubmitted, d, "ST01", "", 0));
        CHECK_THROWS(std::invalid_argument, LibraryEvent(LibraryEventType::PenaltyCollected, d, "ST01", "ST01", -1000));
    }
}

void TestEventNotificationYC3()
{
    TestLibraryEventInvariants();

    DateOnly today(2026, 5, 10);
    FixedClock clock(today);
    Library lib("Thư viện Test", clock);
    FakeNotifier notifier;

    // 1. Bỏ qua nullptr và chặn đăng ký trùng
    lib.AddNotificationListener(nullptr);
    lib.AddNotificationListener(&notifier);
    lib.AddNotificationListener(&notifier); // Đăng ký trùng -> chỉ nhận 1 lần

    // Chuẩn bị dữ liệu
    lib.AddReader(std::make_unique<Student>("ST01", "Nguyen Van A", "0901234567", 0, "CNTT"));
    lib.AddLibrarian(std::make_unique<Librarian>("LB01", "Tran Thi B", "0907654321", Shift(TimeOnly(7, 0), TimeOnly(17, 0))));
    lib.AddBook(std::make_unique<Textbook>("TB01", "CTDL", "Author", today, today, "A1", BookStatus::Available, "CS"));
    lib.AddBook(std::make_unique<Textbook>("TB02", "HDH", "Author", today, today, "A2", BookStatus::Available, "CS"));

    Reader* reader = lib.FindReader("ST01");
    Librarian* librarian = lib.FindLibrarian("LB01");
    Book* book1 = lib.FindBook("TB01");
    Book* book2 = lib.FindBook("TB02");

    // 2. Sự kiện SLIP_SUBMITTED (từ AddSlip trong SendToLibrary)
    auto slip1 = std::make_shared<BorrowingSlip>(reader);
    CHECK(slip1->AddBook(book1).success);
    CHECK(slip1->SendToLibrary(lib, SlipStatus::WaitingForPickup).success);
    CHECK(notifier.Count() == 1);
    CHECK(notifier.Last().GetType() == LibraryEventType::SlipSubmitted);
    CHECK(notifier.Last().GetDate() == today);
    CHECK(notifier.Last().GetRecipientId() == "ST01");
    CHECK(notifier.Last().GetReferenceId() == slip1->GetID());

    // 3. Sự kiện SLIP_HANDED_OVER
    CHECK(lib.HandoverSlip(slip1->GetID(), librarian).success);
    CHECK(notifier.Count() == 2);
    CHECK(notifier.Last().GetType() == LibraryEventType::SlipHandedOver);
    CHECK(notifier.Last().GetDate() == today);
    CHECK(notifier.Last().GetRecipientId() == "ST01");
    CHECK(notifier.Last().GetReferenceId() == slip1->GetID());

    // 4. Sự kiện SLIP_RETURNED
    CHECK(lib.ReturnSlip(slip1->GetID(), 0, 0).success);
    CHECK(notifier.Count() == 3);
    CHECK(notifier.Last().GetType() == LibraryEventType::SlipReturned);
    CHECK(notifier.Last().GetDate() == today);
    CHECK(notifier.Last().GetRecipientId() == "ST01");
    CHECK(notifier.Last().GetReferenceId() == slip1->GetID());

    // 5. Sự kiện PENALTY_COLLECTED
    reader->AddDebt(50000);
    CHECK(lib.CollectPenalty("ST01", 20000).success);
    CHECK(notifier.Count() == 4);
    CHECK(notifier.Last().GetType() == LibraryEventType::PenaltyCollected);
    CHECK(notifier.Last().GetDate() == today);
    CHECK(notifier.Last().GetRecipientId() == "ST01");
    CHECK(notifier.Last().GetAmount() == 20000);

    // 6. Sự kiện SLIP_CANCELLED
    auto slip2 = std::make_shared<BorrowingSlip>(reader);
    CHECK(slip2->AddBook(book2).success);
    CHECK(slip2->SendToLibrary(lib, SlipStatus::WaitingForPickup).success);
    CHECK(notifier.Count() == 5); // SlipSubmitted cho slip2

    CHECK(lib.CancelSlip(slip2->GetID()).success);
    CHECK(notifier.Count() == 6);
    CHECK(notifier.Last().GetType() == LibraryEventType::SlipCancelled);
    CHECK(notifier.Last().GetDate() == today);
    CHECK(notifier.Last().GetRecipientId() == "ST01");
    CHECK(notifier.Last().GetReferenceId() == slip2->GetID());

    // 7. Gỡ đăng ký thì không nhận thông báo nữa
    lib.RemoveNotificationListener(&notifier);
    CHECK(lib.CollectPenalty("ST01", 10000).success);
    CHECK(notifier.Count() == 6);
}
