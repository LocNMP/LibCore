// Phụ trách: TV3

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

#include <memory>
#include <stdexcept>
#include <vector>

namespace
{
    void TestFinesThroughBookPointer()
    {
        const DateOnly today(2026, 3, 1);
        Textbook tb("1", "A", "B", DateOnly(2020, 1, 1), today, "K", BookStatus::Available, "OOP");
        ReferenceBook rb("1", "A", "B", DateOnly(2020, 1, 1), today, "K", BookStatus::Available, "CS", RBClassify::Not_Unique);
        Thesis th("1", "A", "B", DateOnly(2020, 1, 1), today, "K", BookStatus::Available, "CNTT", "GS", "Kỹ sư");

        const std::vector<const Book*> books = { &tb, &rb, &th };
        long long total = 0;
        for (const Book* b : books)
        {
            total += b->GetOverdateFined();   // đa hình: mỗi lớp con tự định mức phạt
        }
        CHECK(books[0]->GetOverdateFined() == 5000);
        CHECK(books[1]->GetOverdateFined() == 20000);
        CHECK(books[2]->GetOverdateFined() == 25000);
        CHECK(total == 50000);
    }

    void TestBorrowRulesAndOverdueWithFakeClock()
    {
        FakeClock clock(DateOnly(2026, 3, 1), TimeOnly(9, 0));
        Library lib("Thư viện Test", clock);

        lib.AddBook(std::make_unique<Textbook>("TB0001", "Giáo trình OOP", "TS. A", DateOnly(2022, 5, 1), clock.Today(), "A01", BookStatus::Available, "OOP"));
        lib.AddBook(std::make_unique<ReferenceBook>("RB0001", "Từ điển Quý", "NXB BK", DateOnly(2021, 1, 1), clock.Today(), "B01", BookStatus::Available, "CS", RBClassify::Unique));
        lib.AddBook(std::make_unique<ReferenceBook>("RB0002", "Sổ tay AI", "NXB BK", DateOnly(2021, 1, 1), clock.Today(), "B02", BookStatus::Available, "AI", RBClassify::Not_Unique));
        lib.AddBook(std::make_unique<Thesis>("TH0001", "Luận văn AI", "SV X", DateOnly(2024, 6, 1), clock.Today(), "C01", BookStatus::Available, "Trí tuệ Nhân tạo", "GS. B", "Kỹ sư"));

        lib.AddReader(std::make_unique<Student>("ST0001", "SV Phần mềm", "0901111111", 0, "Kỹ thuật Phần mềm"));
        lib.AddReader(std::make_unique<Lecturer>("LT001", "GV Khoa CNTT", "0902222222", 0, "Khoa CNTT"));
        lib.AddLibrarian(std::make_unique<Librarian>("LB01", "Thủ thư Sáng", "0903333333", Shift(TimeOnly(7, 0), TimeOnly(12, 0))));

        Reader* student = lib.FindReader("ST0001");
        Reader* lecturer = lib.FindReader("LT001");
        Librarian* librarian = lib.FindLibrarian("LB01");

        // CanBorrowBy gọi qua Book*: sách độc bản và luận văn khác ngành đều từ chối sinh viên.
        CHECK(!lib.FindBook("RB0001")->CanBorrowBy(*student).success);
        CHECK(!lib.FindBook("TH0001")->CanBorrowBy(*student).success);
        CHECK(lib.FindBook("TH0001")->CanBorrowBy(*lecturer).success);

        auto studentSlip = std::make_shared<BorrowingSlip>(student);
        CHECK(!studentSlip->AddBook(lib.FindBook("RB0001")).success);
        CHECK(!studentSlip->AddBook(lib.FindBook("TH0001")).success);
        CHECK(studentSlip->AddBook(lib.FindBook("TB0001")).success);
        CHECK(studentSlip->AddBook(lib.FindBook("RB0002")).success);
        CHECK(student->GetCurrBorrowAmount() == 2);
        CHECK_THROWS(std::logic_error, studentSlip->GetDueDate());   // chưa bàn giao

        CHECK(studentSlip->SendToLibrary(lib, SlipStatus::WaitingForPickup).success);
        CHECK(studentSlip->GetID() == "SLIP1");

        // Ngoài ca (13:00): bàn giao bị từ chối, phiếu giữ nguyên trạng thái.
        clock.SetTime(TimeOnly(13, 0));
        CHECK(!lib.HandoverSlip("SLIP1", librarian).success);
        CHECK(studentSlip->GetStatus() == SlipStatus::WaitingForPickup);

        clock.SetTime(TimeOnly(9, 30));
        CHECK(lib.HandoverSlip("SLIP1", librarian).success);
        CHECK(studentSlip->GetDueDate() == DateOnly(2026, 3, 15));

        // Tua 18 ngày -> quá hạn 4 ngày: 4 * (5.000 + 20.000) + 1 sách hỏng 100.000 = 200.000.
        clock.AdvanceDays(18);
        auto overdue = lib.GetOverdueSlips();
        CHECK(overdue.size() == 1u && overdue[0].overdueDays == 4);
        CHECK(lib.ReturnSlip("SLIP1", 1, 0).success);
        CHECK(studentSlip->GetTotalFine() == 200000);
        CHECK(student->GetTotalDebt() == 200000);
        CHECK(student->GetCurrBorrowAmount() == 0);

        // Giảng viên: luận văn mọi ngành, hạn 45 ngày, giảm 50%: 4 * 25.000 * 0,5 = 50.000.
        auto lecturerSlip = std::make_shared<BorrowingSlip>(lecturer);
        CHECK(lecturerSlip->AddBook(lib.FindBook("TH0001")).success);
        CHECK(lecturerSlip->SendToLibrary(lib, SlipStatus::WaitingForPickup).success);
        CHECK(lib.HandoverSlip(lecturerSlip->GetID(), librarian).success);
        CHECK(lecturerSlip->GetDueDate() == DateOnly(2026, 3, 19).AddDays(45));
        clock.AdvanceDays(49);
        CHECK(lib.ReturnSlip(lecturerSlip->GetID(), 0, 0).success);
        CHECK(lecturerSlip->GetTotalFine() == 50000);
        CHECK(lecturer->GetTotalDebt() == 50000);
    }

    void TestSearchUsesPolymorphicKeys()
    {
        FakeClock clock(DateOnly(2026, 3, 1), TimeOnly(9, 0));
        Library lib("Thư viện Tìm kiếm", clock);
        lib.AddBook(std::make_unique<Textbook>("TB0001", "Giáo trình OOP", "TS. A", DateOnly(2022, 5, 1), clock.Today(), "A01", BookStatus::Available, "Lập trình"));
        lib.AddBook(std::make_unique<Thesis>("TH0001", "Nghiên cứu mạng nơ-ron", "SV X", DateOnly(2024, 6, 1), clock.Today(), "C01", BookStatus::Available, "Trí tuệ Nhân tạo", "GS. B", "Kỹ sư"));

        CHECK(lib.SearchBook("oop").size() == 1u);                         // theo tên, khác hoa/thường
        CHECK(lib.SearchBook("lập trình").size() == 1u);                   // theo môn học (Textbook)
        CHECK(lib.SearchBook("TRÍ TUỆ").size() == 1u);                     // theo chuyên ngành (Thesis)
        CHECK(lib.SearchBook("không có").empty());
        CHECK(lib.SearchBook("   ").size() == 2u);                         // từ khóa trống -> toàn bộ kho
    }
}

void TestPolymorphismAndFakeClockOverdueMC3()
{
    TestFinesThroughBookPointer();
    TestBorrowRulesAndOverdueWithFakeClock();
    TestSearchUsesPolymorphicKeys();
}
