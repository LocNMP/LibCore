// Phụ trách: TV5

#include "TestFramework.h"
#include "TestSuites.h"

#include "domain/people/Librarian.h"
#include "domain/time/DateTime.h"
#include "domain/time/Shift.h"
#include "fakes/FakeClock.h"

#include <stdexcept>

namespace
{
    void TestDateOnly()
    {
        DateOnly leap(2024, 2, 29);
        CHECK(leap.ToString() == "29/02/2024");
        CHECK(leap.AddDays(1) == DateOnly(2024, 3, 1));
        CHECK(DateOnly(2023, 12, 31).AddDays(1) == DateOnly(2024, 1, 1));   // qua năm
        CHECK(DateOnly(2024, 3, 1).AddDays(-1) == DateOnly(2024, 2, 29));   // lùi qua tháng nhuận
        CHECK(DateOnly(2026, 3, 15).DayNumber() - DateOnly(2026, 3, 1).DayNumber() == 14);

        CHECK_THROWS(std::invalid_argument, DateOnly(2025, 2, 29));   // không nhuận
        CHECK_THROWS(std::invalid_argument, DateOnly(1900, 2, 29));   // chia hết 100 nhưng không 400
        CHECK(DateOnly(2000, 2, 29).GetDay() == 29);                  // chia hết 400
        CHECK_THROWS(std::invalid_argument, DateOnly(2026, 13, 1));
        CHECK_THROWS(std::invalid_argument, DateOnly(2026, 4, 31));
        CHECK_THROWS(std::invalid_argument, DateOnly(0, 1, 1));

        CHECK(DateOnly::ParseExact("05/01/2026") == DateOnly(2026, 1, 5));
        DateOnly parsed(2000, 1, 1);
        CHECK(!DateOnly::TryParseExact("31/02/2026", parsed));
        CHECK(!DateOnly::TryParseExact("2026-01-05", parsed));
        CHECK(parsed == DateOnly(2000, 1, 1));                        // parse hỏng thì giữ nguyên
        CHECK_THROWS(std::invalid_argument, DateOnly::ParseExact("abc"));

        CHECK(DateOnly(2026, 1, 1) < DateOnly(2026, 1, 2));
        CHECK(DateOnly(2026, 1, 2) >= DateOnly(2026, 1, 2));
        CHECK(DateOnly(2026, 1, 1) != DateOnly(2026, 1, 2));
    }

    void TestTimeOnly()
    {
        CHECK(TimeOnly(7, 5).ToString() == "07:05");
        CHECK_THROWS(std::invalid_argument, TimeOnly(24, 0));
        CHECK_THROWS(std::invalid_argument, TimeOnly(12, 60));
        CHECK_THROWS(std::invalid_argument, TimeOnly(-1, 0));
        CHECK(TimeOnly::Parse("23:59") == TimeOnly(23, 59));
        TimeOnly t(0, 0);
        CHECK(!TimeOnly::TryParseExact("25:00", t));
        CHECK(TimeOnly(8, 0) < TimeOnly(8, 1));
    }

    void TestShift()
    {
        Shift morning1(TimeOnly(7, 0), TimeOnly(12, 0));
        Shift morning2(TimeOnly(7, 0), TimeOnly(12, 0));
        Shift afternoon(TimeOnly(12, 0), TimeOnly(17, 0));
        CHECK(morning1 == morning2);
        CHECK(morning1 != afternoon);
        CHECK(morning1.IsInShift(TimeOnly(7, 0)));     // biên đầu tính vào ca
        CHECK(morning1.IsInShift(TimeOnly(11, 59)));
        CHECK(!morning1.IsInShift(TimeOnly(12, 0)));   // biên cuối KHÔNG tính
        CHECK(!morning1.IsInShift(TimeOnly(6, 59)));

        CHECK_THROWS(std::invalid_argument, Shift(TimeOnly(12, 0), TimeOnly(12, 0)));   // ca rỗng
        CHECK_THROWS(std::invalid_argument, Shift(TimeOnly(22, 0), TimeOnly(6, 0)));    // ca qua đêm
    }

    void TestLibrarianOnDutyWithFakeClock()
    {
        FakeClock clock(DateOnly(2026, 6, 1), TimeOnly(7, 0));
        Librarian lb("01", "Thủ thư", "0909999999", Shift(TimeOnly(7, 0), TimeOnly(12, 0)));
        CHECK(lb.GetID() == "LB01");
        CHECK(lb.CheckOnDuty(clock));
        clock.SetTime(TimeOnly(12, 0));
        CHECK(!lb.CheckOnDuty(clock));
        clock.SetTime(TimeOnly(11, 59));
        CHECK(lb.CheckOnDuty(clock));
        CHECK(lb.ToCSV() == "LB01;Thủ thư;0909999999;07:00;12:00");
    }
}

void TestValueObjectsAndBoundaries()
{
    TestDateOnly();
    TestTimeOnly();
    TestShift();
    TestLibrarianOnDutyWithFakeClock();
}
