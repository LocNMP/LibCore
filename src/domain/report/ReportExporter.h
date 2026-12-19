#ifndef DOMAIN_REPORT_REPORT_EXPORTER_H
#define DOMAIN_REPORT_REPORT_EXPORTER_H

// Phụ trách: TV5 (YC2 - Xuất báo cáo đa định dạng)

#include "domain/common/OperationResult.h"

#include <string>

class Library;
class Librarian;

// Định dạng báo cáo: thuần, không trạng thái, KHÔNG đọc/ghi console hay file.
// Chỉ đọc Library (const) và trả về toàn bộ nội dung báo cáo dưới dạng chuỗi.
// Nội dung gồm: tình trạng kho (GetBookStats), phiếu quá hạn (GetOverdueSlips),
// độc giả nợ phạt giảm dần (GetDebtorsSorted) và ngày lập báo cáo (lib.GetClock().Today()).
class IReportFormatter
{
public:
    virtual std::string GetFormatName() const = 0;     // ví dụ "Plain Text"
    virtual std::string GetFileExtension() const = 0;  // ví dụ ".txt"
    virtual std::string Format(const Library& lib) const = 0;
    virtual ~IReportFormatter() = default;
};

class PlainTextReportFormatter : public IReportFormatter
{
public:
    std::string GetFormatName() const override;
    std::string GetFileExtension() const override;
    std::string Format(const Library& lib) const override;
};

class CsvReportFormatter : public IReportFormatter
{
public:
    std::string GetFormatName() const override;
    std::string GetFileExtension() const override;
    std::string Format(const Library& lib) const override;
};

class MarkdownReportFormatter : public IReportFormatter
{
public:
    std::string GetFormatName() const override;
    std::string GetFileExtension() const override;
    std::string Format(const Library& lib) const override;
};

// Điểm vào nghiệp vụ: chỉ thủ thư ĐANG TRONG CA (CheckOnDuty với lib.GetClock()) mới được xuất báo cáo.
// Thêm định dạng mới = thêm 1 lớp con IReportFormatter, không sửa Library hay ReportExporter.
class ReportExporter
{
public:
    static OperationResult Export(const Library& lib,
                                  const Librarian& requester,
                                  const IReportFormatter& formatter,
                                  std::string& outContent);
};

#endif
