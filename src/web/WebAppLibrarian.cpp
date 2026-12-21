// Giao diện web (tùy chọn): nghiệp vụ của thủ thư, tương ứng các mục của LibrarianProgram.

#include "web/WebApp.h"
#include "web/Json.h"
#include "web/WebJson.h"

#include "domain/books/ReferenceBook.h"
#include "domain/books/Textbook.h"
#include "domain/books/Thesis.h"
#include "domain/common/DomainUtils.h"
#include "domain/people/Lecturer.h"
#include "domain/people/Student.h"
#include "domain/report/ReportExporter.h"

#include <stdexcept>

// ===================== Phiếu mượn & phạt =====================

std::string WebApp::Slips(const HttpRequest& request, Session&) {
    const SlipStatus status = ParseSlipStatus(request.Param("status"));
    const std::string readerId = DomainUtils::ToUpperUtf8(DomainUtils::Trim(request.Param("reader")));
    Json::Array slips;
    for (const auto& slip : this->library.GetList_of_BorrowingSlip()) {
        if (slip->GetStatus() != status) continue;
        if (!readerId.empty() && slip->GetBorrower()->GetID() != readerId) continue;
        slips.Raw(WebJson::FromSlip(*slip));
    }
    return Json::Object().Bool("ok", true).Raw("slips", slips.Str()).Str();
}

std::string WebApp::SlipHandover(const HttpRequest& request, Session& session) {
    return ResultJson(this->library.HandoverSlip(request.Param("id"), session.librarian));
}

std::string WebApp::SlipCancel(const HttpRequest& request, Session&) {
    return ResultJson(this->library.CancelSlip(request.Param("id")));
}

std::string WebApp::SlipReturn(const HttpRequest& request, Session&) {
    const auto slip = this->library.FindSlip(request.Param("id"));
    if (slip == nullptr) {
        return ResultJson(OperationResult::Fail("[LỖI] Không tìm thấy phiếu " + request.Param("id") + "!"));
    }

    // Tình trạng từng cuốn theo đúng thứ tự trong phiếu, ví dụ "Available,Damaged".
    std::vector<BookStatus> conditions;
    int damaged = 0;
    int lost = 0;
    for (const std::string& text : DomainUtils::Split(request.Param("conditions"), ',')) {
        const BookStatus condition = ParseBookStatus(text);
        if (condition == BookStatus::Damaged) {
            ++damaged;
        } else if (condition == BookStatus::Lost) {
            ++lost;
        } else if (condition != BookStatus::Available) {
            throw std::invalid_argument("Tình trạng sách khi trả không hợp lệ!");
        }
        conditions.push_back(condition);
    }
    const std::vector<Book*>& books = slip->GetBorrowBooks();
    if (conditions.size() != books.size()) {
        throw std::invalid_argument("Phải chọn tình trạng cho từng cuốn sách trong phiếu!");
    }

    // Giống LibrarianProgram: chỉ đổi trạng thái sách sau khi Domain nhận trả thành công.
    const OperationResult result = this->library.ReturnSlip(slip->GetID(), damaged, lost);
    if (result.success) {
        for (std::size_t i = 0; i < books.size(); ++i) books[i]->ChangeStatus(conditions[i]);
    }
    return ResultJson(result);
}

std::string WebApp::CollectPenalty(const HttpRequest& request, Session&) {
    long long amount = 0;
    if (!DomainUtils::TryParseLongLong(request.Param("amount"), amount)) {
        return ResultJson(OperationResult::Fail("[LỖI] Vui lòng nhập một số tiền hợp lệ!"));
    }
    return ResultJson(this->library.CollectPenalty(request.Param("id"), amount));
}

// ===================== Quản lý độc giả =====================

std::string WebApp::Readers(const HttpRequest&, Session&) {
    Json::Array readers;
    for (const Reader* reader : this->library.GetList_of_Reader()) readers.Raw(WebJson::FromReader(*reader));
    return Json::Object().Bool("ok", true).Raw("readers", readers.Str()).Str();
}

std::string WebApp::ReaderDetails(const HttpRequest& request, Session&) {
    const Reader* reader = this->library.FindReader(request.Param("id"));
    if (reader == nullptr) {
        return ResultJson(OperationResult::Fail("[LỖI] Không tìm thấy độc giả " + request.Param("id") + "!"));
    }
    return Json::Object()
        .Bool("ok", true)
        .Raw("reader", WebJson::FromReader(*reader))
        .Raw("details", WebJson::FromDetails(reader->GetDetails()))
        .Str();
}

std::string WebApp::ReaderAdd(const HttpRequest& request, Session&) {
    const std::string type = request.Param("type");
    const std::string id = request.Param("id");
    const std::string name = request.Param("name");
    const std::string phone = request.Param("phone");
    const std::string unit = request.Param("unit");   // chuyên ngành (ST) hoặc khoa / viện (LT)

    if (type == "ST") return ResultJson(this->library.AddReader(std::make_unique<Student>(id, name, phone, 0, unit)));
    if (type == "LT") return ResultJson(this->library.AddReader(std::make_unique<Lecturer>(id, name, phone, 0, unit)));
    throw std::invalid_argument("Loại độc giả không hợp lệ!");
}

std::string WebApp::ReaderPhone(const HttpRequest& request, Session&) {
    return ResultJson(this->library.UpdateReaderPhone(request.Param("id"), request.Param("phone")));
}

std::string WebApp::ReaderRemove(const HttpRequest& request, Session& session) {
    // Phiên và giỏ đang mở giữ Reader*: xóa độc giả lúc này sẽ để lại con trỏ treo, nên phải từ chối.
    const Reader* reader = this->library.FindReader(request.Param("id"));
    for (const auto& entry : this->sessions) {
        const Session& other = entry.second;
        if (reader == nullptr || other.cart == nullptr || other.cart->GetBorrower() != reader) continue;
        return ResultJson(OperationResult::Fail(
            &other == &session ? "[TỪ CHỐI] Bạn đang lập phiếu cho độc giả này!"
                               : "[TỪ CHỐI] Độc giả này đang đăng nhập hoặc đang được lập phiếu ở phiên khác!"));
    }
    return ResultJson(this->library.RemoveReader(request.Param("id")));
}

std::string WebApp::Overdue(const HttpRequest&, Session&) {
    Json::Array rows;
    for (const auto& item : this->library.GetOverdueSlips()) {
        rows.Raw(Json::Object()
            .Raw("slip", WebJson::FromSlip(*item.slip))
            .Number("days", item.overdueDays)
            .Str());
    }
    return Json::Object().Bool("ok", true).Raw("overdue", rows.Str()).Str();
}

std::string WebApp::Debtors(const HttpRequest&, Session&) {
    Json::Array readers;
    for (const Reader* reader : this->library.GetDebtorsSorted()) readers.Raw(WebJson::FromReader(*reader));
    return Json::Object().Bool("ok", true).Raw("readers", readers.Str()).Str();
}

// ===================== Quản lý kho sách =====================

std::string WebApp::Stats(const HttpRequest&, Session&) {
    const BookStats stats = this->library.GetBookStats();
    return Json::Object()
        .Bool("ok", true)
        .Number("total", stats.total)
        .Number("available", stats.available)
        .Number("reserved", stats.reserved)
        .Number("borrowed", stats.borrowed)
        .Number("damaged", stats.damaged)
        .Number("lost", stats.lost)
        .Str();
}

std::string WebApp::BorrowedBooks(const HttpRequest&, Session&) {
    Json::Array rows;
    for (const auto& slip : this->library.GetList_of_BorrowingSlip()) {
        if (slip->GetStatus() != SlipStatus::Borrowing) continue;
        for (const Book* book : slip->GetBorrowBooks()) {
            rows.Raw(Json::Object()
                .Raw("book", WebJson::FromBook(*book))
                .Text("readerId", slip->GetBorrower()->GetID())
                .Text("readerName", slip->GetBorrower()->GetName())
                .Text("dueDate", slip->GetDueDate().ToString())
                .Str());
        }
    }
    return Json::Object().Bool("ok", true).Raw("rows", rows.Str()).Str();
}

std::string WebApp::BookAdd(const HttpRequest& request, Session&) {
    const std::string type = request.Param("type");
    const std::string id = request.Param("id");
    const std::string name = request.Param("name");
    const std::string author = request.Param("author");
    const std::string location = request.Param("location");
    const std::string topic = request.Param("topic");   // môn học (TB), lĩnh vực (RB) hoặc chuyên ngành (TH)
    const DateOnly published = DateOnly::ParseExact(DomainUtils::Trim(request.Param("published")));
    const DateOnly today = this->library.GetClock().Today();
    const BookStatus status = BookStatus::Available;

    if (type == "TB") {
        return ResultJson(this->library.AddBook(
            std::make_unique<Textbook>(id, name, author, published, today, location, status, topic)));
    }
    if (type == "TH") {
        return ResultJson(this->library.AddBook(std::make_unique<Thesis>(
            id, name, author, published, today, location, status, topic,
            request.Param("advisor"), request.Param("degree"))));
    }
    if (type == "RB") {
        const RBClassify classify = request.Param("unique") == "1" ? RBClassify::Unique : RBClassify::Not_Unique;
        return ResultJson(this->library.AddBook(
            std::make_unique<ReferenceBook>(id, name, author, published, today, location, status, topic, classify)));
    }
    throw std::invalid_argument("Loại sách không hợp lệ!");
}

std::string WebApp::BookLocation(const HttpRequest& request, Session&) {
    return ResultJson(this->library.UpdateBookLocation(request.Param("id"), request.Param("location")));
}

std::string WebApp::BookChangeStatus(const HttpRequest& request, Session&) {
    return ResultJson(this->library.ChangeBookStatus(request.Param("id"), ParseBookStatus(request.Param("status"))));
}

std::string WebApp::BookRemove(const HttpRequest& request, Session&) {
    // Library chỉ biết các phiếu đã gửi. Giỏ chưa gửi (và lịch sử Undo của giỏ) nằm ở tầng web,
    // nên tầng web phải tự chặn để không ai giữ Book* đã bị hủy.
    const Book* book = this->library.FindBook(request.Param("id"));
    for (const auto& entry : this->sessions) {
        if (book == nullptr || entry.second.touchedBooks.count(book) == 0) continue;
        return ResultJson(OperationResult::Fail(
            "[TỪ CHỐI] Sách [" + book->GetID() + "] đang nằm trong giỏ hoặc lịch sử hoàn tác của một phiên đang mở!"));
    }
    return ResultJson(this->library.RemoveBook(request.Param("id")));
}

// ===================== Báo cáo (YC2) =====================

std::string WebApp::Report(const HttpRequest& request, Session& session) {
    const PlainTextReportFormatter plainText;
    const CsvReportFormatter csv;
    const MarkdownReportFormatter markdown;
    const std::vector<const IReportFormatter*> formatters = { &plainText, &csv, &markdown };

    for (const IReportFormatter* formatter : formatters) {
        if (formatter->GetFileExtension() != "." + request.Param("format")) continue;

        std::string content;
        const OperationResult result = ReportExporter::Export(this->library, *session.librarian, *formatter, content);
        if (!result.success) return ResultJson(result);

        const DateOnly today = this->library.GetClock().Today();
        const std::string fileName = "BaoCao_" + DomainUtils::ZeroPad(today.GetYear(), 4) +
                                     DomainUtils::ZeroPad(today.GetMonth(), 2) +
                                     DomainUtils::ZeroPad(today.GetDay(), 2) + formatter->GetFileExtension();
        return Json::Object()
            .Bool("ok", true)
            .Text("message", result.message)
            .Text("fileName", fileName)
            .Text("content", content)
            .Str();
    }
    throw std::invalid_argument("Định dạng báo cáo không hợp lệ!");
}
