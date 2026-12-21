// Phụ trách: TV5 (YC2 - Xuất báo cáo đa định dạng)

#include "domain/report/ReportExporter.h"

#include "domain/Library.h"
#include "domain/common/DomainUtils.h"

#include <sstream>
#include <utility>

namespace
{
    // Ô CSV: bọc ngoặc kép nếu chứa dấu phân cách / ngoặc kép / xuống dòng.
    std::string CsvCell(const std::string& value)
    {
        bool needQuote = value.find_first_of(",\"\n") != std::string::npos;
        if (!needQuote) return value;
        std::string escaped;
        for (char ch : value)
        {
            if (ch == '"') escaped += "\"\"";
            else escaped += ch;
        }
        return "\"" + escaped + "\"";
    }

    // Ô Markdown: thay '|' để không làm vỡ bảng.
    std::string MdCell(const std::string& value)
    {
        std::string out;
        for (char ch : value)
        {
            if (ch == '|') out += "\\|";
            else out += ch;
        }
        return out;
    }
}

// ===================== Plain Text =====================

std::string PlainTextReportFormatter::GetFormatName() const
{
    return "Plain Text";
}

std::string PlainTextReportFormatter::GetFileExtension() const
{
    return ".txt";
}

std::string PlainTextReportFormatter::Format(const Library& lib) const
{
    const BookStats stats = lib.GetBookStats();
    const std::vector<OverdueSlipInfo> overdue = lib.GetOverdueSlips();
    const std::vector<Reader*> debtors = lib.GetDebtorsSorted();

    std::ostringstream out;
    out << "BÁO CÁO VẬN HÀNH THƯ VIỆN: " << lib.GetName() << "\n";
    out << "Ngày lập: " << lib.GetClock().Today().ToString() << "\n\n";

    out << "1. TÌNH TRẠNG KHO SÁCH\n";
    out << "   Tổng số       : " << stats.total << "\n";
    out << "   Sẵn sàng      : " << stats.available << "\n";
    out << "   Đã đặt trước  : " << stats.reserved << "\n";
    out << "   Đang mượn     : " << stats.borrowed << "\n";
    out << "   Hư hỏng       : " << stats.damaged << "\n";
    out << "   Thất lạc      : " << stats.lost << "\n\n";

    out << "2. PHIẾU QUÁ HẠN (" << overdue.size() << ")\n";
    if (overdue.empty())
    {
        out << "   (không có)\n";
    }
    for (const OverdueSlipInfo& info : overdue)
    {
        out << "   - " << info.slip->GetID() << " | Độc giả " << info.slip->GetBorrower()->GetID()
            << " | Hạn trả " << info.slip->GetDueDate().ToString()
            << " | Quá hạn " << info.overdueDays << " ngày\n";
    }
    out << "\n";

    out << "3. ĐỘC GIẢ NỢ PHẠT (" << debtors.size() << ")\n";
    if (debtors.empty())
    {
        out << "   (không có)\n";
    }
    for (const Reader* r : debtors)
    {
        out << "   - " << r->GetID() << " | " << r->GetName()
            << " | Nợ " << DomainUtils::FormatNumber(r->GetTotalDebt()) << " VNĐ\n";
    }
    return out.str();
}

// ===================== CSV =====================

std::string CsvReportFormatter::GetFormatName() const
{
    return "CSV";
}

std::string CsvReportFormatter::GetFileExtension() const
{
    return ".csv";
}

std::string CsvReportFormatter::Format(const Library& lib) const
{
    const BookStats stats = lib.GetBookStats();
    const std::vector<OverdueSlipInfo> overdue = lib.GetOverdueSlips();
    const std::vector<Reader*> debtors = lib.GetDebtorsSorted();

    std::ostringstream out;
    out << "Section,Key,Value1,Value2,Value3\n";
    out << "Report,Library," << CsvCell(lib.GetName()) << ",,\n";
    out << "Report,Date," << lib.GetClock().Today().ToString() << ",,\n";
    out << "BookStats,Total," << stats.total << ",,\n";
    out << "BookStats,Available," << stats.available << ",,\n";
    out << "BookStats,Reserved," << stats.reserved << ",,\n";
    out << "BookStats,Borrowed," << stats.borrowed << ",,\n";
    out << "BookStats,Damaged," << stats.damaged << ",,\n";
    out << "BookStats,Lost," << stats.lost << ",,\n";
    for (const OverdueSlipInfo& info : overdue)
    {
        out << "Overdue," << info.slip->GetID() << "," << info.slip->GetBorrower()->GetID() << ","
            << info.slip->GetDueDate().ToString() << "," << info.overdueDays << "\n";
    }
    for (const Reader* r : debtors)
    {
        out << "Debtor," << r->GetID() << "," << CsvCell(r->GetName()) << "," << r->GetTotalDebt() << ",\n";
    }
    return out.str();
}

// ===================== Markdown =====================

std::string MarkdownReportFormatter::GetFormatName() const
{
    return "Markdown";
}

std::string MarkdownReportFormatter::GetFileExtension() const
{
    return ".md";
}

std::string MarkdownReportFormatter::Format(const Library& lib) const
{
    const BookStats stats = lib.GetBookStats();
    const std::vector<OverdueSlipInfo> overdue = lib.GetOverdueSlips();
    const std::vector<Reader*> debtors = lib.GetDebtorsSorted();

    std::ostringstream out;
    out << "# Báo cáo vận hành thư viện: " << MdCell(lib.GetName()) << "\n\n";
    out << "Ngày lập: " << lib.GetClock().Today().ToString() << "\n\n";

    out << "## Tình trạng kho sách\n\n";
    out << "| Trạng thái | Số lượng |\n|---|---|\n";
    out << "| Tổng số | " << stats.total << " |\n";
    out << "| Sẵn sàng | " << stats.available << " |\n";
    out << "| Đã đặt trước | " << stats.reserved << " |\n";
    out << "| Đang mượn | " << stats.borrowed << " |\n";
    out << "| Hư hỏng | " << stats.damaged << " |\n";
    out << "| Thất lạc | " << stats.lost << " |\n\n";

    out << "## Phiếu quá hạn (" << overdue.size() << ")\n\n";
    if (overdue.empty())
    {
        out << "Không có phiếu quá hạn.\n\n";
    }
    else
    {
        out << "| Mã phiếu | Độc giả | Hạn trả | Số ngày quá hạn |\n|---|---|---|---|\n";
        for (const OverdueSlipInfo& info : overdue)
        {
            out << "| " << info.slip->GetID() << " | " << info.slip->GetBorrower()->GetID() << " | "
                << info.slip->GetDueDate().ToString() << " | " << info.overdueDays << " |\n";
        }
        out << "\n";
    }

    out << "## Độc giả nợ phạt (" << debtors.size() << ")\n\n";
    if (debtors.empty())
    {
        out << "Không có độc giả nợ phạt.\n";
    }
    else
    {
        out << "| Mã độc giả | Họ tên | Số nợ (VNĐ) |\n|---|---|---|\n";
        for (const Reader* r : debtors)
        {
            out << "| " << r->GetID() << " | " << MdCell(r->GetName()) << " | "
                << DomainUtils::FormatNumber(r->GetTotalDebt()) << " |\n";
        }
    }
    return out.str();
}

// ===================== ReportExporter =====================

OperationResult ReportExporter::Export(const Library& lib,
                                       const Librarian& requester,
                                       const IReportFormatter& formatter,
                                       std::string& outContent)
{
    if (!requester.CheckOnDuty(lib.GetClock()))
    {
        return OperationResult::Fail(
            "[TỪ CHỐI] Thủ thư [" + requester.GetID() + "] không trong ca trực (Ca trực: " +
            requester.GetWorkShift().GetShiftInfo() + "), không thể xuất báo cáo!"
        );
    }

    // Chỉ gán outContent khi định dạng xong: nếu Format ném thì outContent cũ giữ nguyên.
    std::string content = formatter.Format(lib);
    outContent = std::move(content);
    return OperationResult::Ok("[THÀNH CÔNG] Đã xuất báo cáo định dạng " + formatter.GetFormatName() + "!");
}
