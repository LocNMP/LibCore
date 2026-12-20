// Phụ trách: TV2

#include "TestFramework.h"
#include "TestSuites.h"

// TODO(TV2): Save -> Load qua FakeStorage giữ nguyên dữ liệu (không đụng ổ cứng).

void TestFakeStoragePersistenceRoundtrip()
{
}
// Phụ trách: TV2

#include "TestFramework.h"
#include "TestSuites.h"

#include "domain/Library.h"
#include "domain/books/ReferenceBook.h"
#include "domain/books/Textbook.h"
#include "domain/books/Thesis.h"
#include "domain/people/Lecturer.h"
#include "domain/people/Librarian.h"
#include "domain/people/Student.h"
#include "domain/time/Shift.h"
#include "fakes/FakeClock.h"
#include "fakes/FakeStorage.h"

#include <memory>

void TestFakeStoragePersistenceRoundtrip()
{
    FakeClock clock(DateOnly(2026, 5, 1), TimeOnly(10, 0));
    FakeStorage fakeStorage;

    {
        Library lib1("Lib Save", clock);
        lib1.AddBook(std::make_unique<Textbook>("TB0001", "Clean Architecture", "Martin", DateOnly(2017, 9, 1),
                                                clock.Today(), "A01", BookStatus::Available, "SE"));
        lib1.AddBook(std::make_unique<ReferenceBook>("RB0001", "Từ điển", "NXB", DateOnly(2015, 1, 1),
                                                     clock.Today(), "B01", BookStatus::Available, "CS", RBClassify::Unique));
        lib1.AddBook(std::make_unique<Thesis>("TH0001", "Luận văn AI", "SV X", DateOnly(2024, 6, 1),
                                              clock.Today(), "C01", BookStatus::Damaged, "AI", "GS. B", "Kỹ sư"));
        lib1.AddReader(std::make_unique<Student>("ST0001", "Trần Bình", "0912345678", 0, "KTPM"));
        lib1.AddReader(std::make_unique<Lecturer>("LT0001", "Lê Hoa", "0912345679", 30000, "Khoa CNTT"));
        lib1.AddLibrarian(std::make_unique<Librarian>("LB01", "Lê An", "0987654321", Shift(TimeOnly(8, 0), TimeOnly(17, 0))));

        auto slip = std::make_shared<BorrowingSlip>(lib1.FindReader("ST0001"));
        CHECK(slip->AddBook(lib1.FindBook("TB0001")).success);
        CHECK(slip->SendToLibrary(lib1, SlipStatus::WaitingForPickup).success);
        CHECK(lib1.HandoverSlip(slip->GetID(), lib1.FindLibrarian("LB01")).success);

        fakeStorage.Save(lib1);
        CHECK(fakeStorage.GetSaveCount() == 1);
        CHECK(fakeStorage.GetSavedSlips().size() == 1u);
    }

    // Nạp lại vào một Library hoàn toàn mới: dữ liệu phải giữ nguyên.
    Library lib2("Lib Reload", clock);
    fakeStorage.Load(lib2);

    CHECK(lib2.GetBookStorage().size() == 3u);
    CHECK(lib2.FindBook("TB0001") != nullptr);
    CHECK(lib2.FindBook("TB0001")->GetStatus() == BookStatus::Borrowed);
    CHECK(lib2.FindBook("TH0001")->GetStatus() == BookStatus::Damaged);
    CHECK(lib2.FindBook("RB0001")->GetOverdateFined() == 20000);   // đúng lớp con được dựng lại

    CHECK(lib2.FindReader("ST0001") != nullptr);
    CHECK(lib2.FindReader("ST0001")->GetCurrBorrowAmount() == 1);
    CHECK(lib2.FindReader("LT0001")->GetTotalDebt() == 30000);
    CHECK(lib2.FindReader("LT0001")->GetMaxBorrowAmount() == 15);

    CHECK(lib2.FindLibrarian("LB01") != nullptr);
    CHECK(lib2.FindLibrarian("LB01")->GetWorkShift() == Shift(TimeOnly(8, 0), TimeOnly(17, 0)));

    auto reloaded = lib2.FindSlip("SLIP1");
    CHECK(reloaded != nullptr);
    CHECK(reloaded->GetStatus() == SlipStatus::Borrowing);
    CHECK(reloaded->GetDueDate() == DateOnly(2026, 5, 15));
    CHECK(reloaded->GetBorrowBooks().size() == 1u);
    CHECK(reloaded->GetBorrowBooks()[0] == lib2.FindBook("TB0001"));

    // Lưu lại lần hai cho ra đúng nội dung phiếu như lần đầu.
    const auto firstSave = fakeStorage.GetSavedSlips();
    fakeStorage.Save(lib2);
    CHECK(fakeStorage.GetSavedSlips() == firstSave);
}
