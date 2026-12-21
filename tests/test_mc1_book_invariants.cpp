// Phụ trách: TV3

#include "TestFramework.h"
#include "TestSuites.h"

#include "domain/books/ReferenceBook.h"
#include "domain/books/Textbook.h"
#include "domain/books/Thesis.h"
#include "domain/time/DateTime.h"
#include "fakes/FakeClock.h"

#include <stdexcept>

namespace
{
    void TestPublishDateBoundaries()
    {
        FakeClock clock(DateOnly(2026, 3, 10), TimeOnly(9, 0));
        const DateOnly today = clock.Today();

        // Biên dưới 1800 được chấp nhận, 1799 bị từ chối.
        Textbook oldest("1", "Sách cổ", "Tác giả", DateOnly(1800, 1, 1), today, "Kệ A01", BookStatus::Available, "Lịch sử");
        CHECK(oldest.GetPublishDate() == DateOnly(1800, 1, 1));
        CHECK_THROWS(std::invalid_argument,
                     Textbook("2", "Quá cổ", "Tác giả", DateOnly(1799, 12, 31), today, "Kệ A01", BookStatus::Available, "Lịch sử"));

        // Đúng hôm nay được chấp nhận, ngày mai (theo FakeClock) bị từ chối.
        Textbook sameDay("3", "Mới in", "Tác giả", today, today, "Kệ A01", BookStatus::Available, "OOP");
        CHECK(sameDay.GetPublishDate() == today);
        CHECK_THROWS(std::invalid_argument,
                     Textbook("4", "Tương lai", "Tác giả", today.AddDays(1), today, "Kệ A01", BookStatus::Available, "OOP"));
    }

    void TestIdAndSemicolonRules()
    {
        const DateOnly today(2026, 3, 10);
        const DateOnly pub(2020, 1, 1);

        // Chuẩn hóa mã: chỉ số -> thêm tiền tố, chữ thường + khoảng trắng -> viết hoa, cắt.
        CHECK(Textbook("1", "A", "B", pub, today, "K", BookStatus::Available, "S").GetID() == "TB1");
        CHECK(Textbook(" tb12 ", "A", "B", pub, today, "K", BookStatus::Available, "S").GetID() == "TB12");
        CHECK(ReferenceBook("7", "A", "B", pub, today, "K", BookStatus::Available, "F", RBClassify::Unique).GetID() == "RB7");
        CHECK(Thesis("9", "A", "B", pub, today, "K", BookStatus::Available, "CNTT", "GS", "Kỹ sư").GetID() == "TH9");

        // Mã sai tiền tố / trống / chứa ';'.
        CHECK_THROWS(std::invalid_argument, Textbook("RB1", "A", "B", pub, today, "K", BookStatus::Available, "S"));
        CHECK_THROWS(std::invalid_argument, Textbook("", "A", "B", pub, today, "K", BookStatus::Available, "S"));
        CHECK_THROWS(std::invalid_argument, Textbook("TB1;", "A", "B", pub, today, "K", BookStatus::Available, "S"));
        CHECK_THROWS(std::invalid_argument, Textbook("TBX", "A", "B", pub, today, "K", BookStatus::Available, "S"));

        // Tên / tác giả / vị trí chứa ';' hoặc trống.
        CHECK_THROWS(std::invalid_argument, Textbook("1", "Bad;Name", "B", pub, today, "K", BookStatus::Available, "S"));
        CHECK_THROWS(std::invalid_argument, Textbook("1", "", "B", pub, today, "K", BookStatus::Available, "S"));
        CHECK_THROWS(std::invalid_argument, Textbook("1", "A", "Tác;giả", pub, today, "K", BookStatus::Available, "S"));
        CHECK_THROWS(std::invalid_argument, Textbook("1", "A", "B", pub, today, "Kệ;A", BookStatus::Available, "S"));
    }

    void TestLocationUpdateKeepsOldValueOnError()
    {
        Textbook tb("1", "A", "B", DateOnly(2020, 1, 1), DateOnly(2026, 1, 1), "Kệ A01", BookStatus::Available, "S");
        CHECK_THROWS(std::invalid_argument, tb.UpdateLocation("Kệ;B"));
        CHECK(tb.GetLocation() == "Kệ A01");
        tb.UpdateLocation("Kệ B02");
        CHECK(tb.GetLocation() == "Kệ B02");
    }

    void TestSameAsAndCsv()
    {
        const DateOnly today(2026, 1, 1);
        Textbook a("1", "Giáo trình OOP", "TS. A", DateOnly(2020, 1, 1), today, "K1", BookStatus::Available, "OOP");
        Textbook b("2", "Giáo trình OOP", "TS. A", DateOnly(2020, 1, 1), today, "K2", BookStatus::Available, "OOP");
        Textbook c("3", "Giáo trình C++", "TS. A", DateOnly(2020, 1, 1), today, "K3", BookStatus::Available, "OOP");
        CHECK(a.SameAs(&b));
        CHECK(!a.SameAs(&c));
        CHECK(a.ToCSV().find("TB1;") == 0);
        CHECK(a.ToCSV().find("Available") != std::string::npos);
    }
}

void TestEntityInvariantsMC1_Book()
{
    TestPublishDateBoundaries();
    TestIdAndSemicolonRules();
    TestLocationUpdateKeepsOldValueOnError();
    TestSameAsAndCsv();
}
