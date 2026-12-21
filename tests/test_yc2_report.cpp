// Phụ trách: TV5

#include "TestFramework.h"
#include "TestSuites.h"

#include "domain/Library.h"
#include "domain/books/Textbook.h"
#include "domain/people/Librarian.h"
#include "domain/people/Student.h"
#include "domain/report/ReportExporter.h"
#include "domain/time/Shift.h"
#include "fakes/FakeClock.h"

#include <memory>
#include <string>
#include <vector>

namespace
{
    bool Has(const std::string& text, const std::string& part)
    {
        return text.find(part) != std::string::npos;
    }

    // Dựng một thư viện có đủ dữ liệu cho cả 3 phần báo cáo: kho, phiếu quá hạn, độc giả nợ.
    void Seed(Library& lib, FakeClock& clock)
    {
        lib.AddBook(std::make_unique<Textbook>("TB0001", "Giáo trình OOP", "TS. A", DateOnly(2022, 1, 1), clock.Today(), "A01", BookStatus::Available, "OOP"));
        lib.AddBook(std::make_unique<Textbook>("TB0002", "Cấu trúc dữ liệu", "TS. B", DateOnly(2022, 1, 1), clock.Today(), "A02", BookStatus::Damaged, "DSA"));
        lib.AddBook(std::make_unique<Textbook>("TB0003", "Mạng máy tính", "TS. C", DateOnly(2022, 1, 1), clock.Today(), "A03", BookStatus::Available, "NET"));
        lib.AddReader(std::make_unique<Student>("ST0001", "Nguyễn An", "0901111111", 0, "CNTT"));
        lib.AddReader(std::make_unique<Student>("ST0002", "Trần Bình", "0901111112", 15000, "CNTT"));
        lib.AddReader(std::make_unique<Student>("ST0003", "Lê Chi", "0901111113", 40000, "CNTT"));
        lib.AddLibrarian(std::make_unique<Librarian>("LB01", "Thủ thư Sáng", "0903333333", Shift(TimeOnly(7, 0), TimeOnly(12, 0))));

        auto slip = std::make_shared<BorrowingSlip>(lib.FindReader("ST0001"));
        slip->AddBook(lib.FindBook("TB0001"));
        slip->SendToLibrary(lib, SlipStatus::WaitingForPickup);
        lib.HandoverSlip(slip->GetID(), lib.FindLibrarian("LB01"));
        clock.AdvanceDays(20);   // hạn 14 ngày -> quá hạn 6 ngày
    }

    void TestThreeFormatsThroughInterface()
    {
        FakeClock clock(DateOnly(2026, 3, 1), TimeOnly(9, 0));
        Library lib("Thư viện Báo cáo", clock);
        Seed(lib, clock);
        const Librarian& lb = *lib.FindLibrarian("LB01");

        PlainTextReportFormatter plainText;
        CsvReportFormatter csv;
        MarkdownReportFormatter markdown;
        const std::vector<const IReportFormatter*> formatters = { &plainText, &csv, &markdown };

        CHECK(plainText.GetFileExtension() == ".txt");
        CHECK(csv.GetFileExtension() == ".csv");
        CHECK(markdown.GetFileExtension() == ".md");

        for (const IReportFormatter* f : formatters)
        {
            std::string content;
            OperationResult res = ReportExporter::Export(lib, lb, *f, content);   // gọi qua IReportFormatter&
            CHECK(res.success);
            CHECK(!content.empty());
            CHECK(Has(content, "21/03/2026"));    // ngày lập báo cáo lấy từ FakeClock
            CHECK(Has(content, "SLIP1"));         // phiếu quá hạn
            CHECK(Has(content, "ST0003"));        // độc giả nợ
        }

        std::string text;
        ReportExporter::Export(lib, lb, plainText, text);
        CHECK(Has(text, "Quá hạn 6 ngày"));
        // Độc giả nợ nhiều hơn đứng trước.
        CHECK(text.find("ST0003") < text.find("ST0002"));

        std::string csvText;
        ReportExporter::Export(lib, lb, csv, csvText);
        CHECK(csvText.find("Section,Key,Value1,Value2,Value3\n") == 0);
        CHECK(Has(csvText, "BookStats,Total,3,,"));
        CHECK(Has(csvText, "BookStats,Damaged,1,,"));
        CHECK(Has(csvText, "Overdue,SLIP1,ST0001,15/03/2026,6"));

        std::string md;
        ReportExporter::Export(lib, lb, markdown, md);
        CHECK(md.find("# ") == 0);
        CHECK(Has(md, "| SLIP1 | ST0001 | 15/03/2026 | 6 |"));
    }

    void TestOffDutyRejectedAndNoMutation()
    {
        FakeClock clock(DateOnly(2026, 3, 1), TimeOnly(9, 0));
        Library lib("Thư viện Báo cáo", clock);
        Seed(lib, clock);
        const Librarian& lb = *lib.FindLibrarian("LB01");
        PlainTextReportFormatter plainText;

        const BookStats before = lib.GetBookStats();
        const long long debtBefore = lib.FindReader("ST0003")->GetTotalDebt();

        // Ngoài ca: bị từ chối và outContent giữ nguyên.
        clock.SetTime(TimeOnly(13, 0));
        std::string content = "giữ nguyên";
        OperationResult res = ReportExporter::Export(lib, lb, plainText, content);
        CHECK(!res.success);
        CHECK(content == "giữ nguyên");

        // Trong ca: xuất được, và việc xuất không làm đổi dữ liệu vận hành.
        clock.SetTime(TimeOnly(10, 0));
        CHECK(ReportExporter::Export(lib, lb, plainText, content).success);
        const BookStats after = lib.GetBookStats();
        CHECK(after.total == before.total && after.available == before.available &&
              after.borrowed == before.borrowed && after.damaged == before.damaged);
        CHECK(lib.FindReader("ST0003")->GetTotalDebt() == debtBefore);
        CHECK(lib.GetList_of_BorrowingSlip().size() == 1u);
    }
}

void TestMultiFormatReportExportYC2()
{
    TestThreeFormatsThroughInterface();
    TestOffDutyRejectedAndNoMutation();
}
