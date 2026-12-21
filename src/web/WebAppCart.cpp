// Giao diện web (tùy chọn): giỏ sách, hoàn tác (YC1), gửi phiếu, lịch sử, lập phiếu tại quầy.
// Luật thêm / bỏ / hoàn tác nằm trọn trong BorrowingSlip; ở đây chỉ gọi và trả kết quả.

#include "web/WebApp.h"
#include "web/Json.h"
#include "web/WebJson.h"

#include "domain/common/DomainUtils.h"

namespace {
    OperationResult NoCart() {
        return OperationResult::Fail("[LỖI] Chưa mở phiếu nào! Hãy nhập mã độc giả trước.");
    }
}

std::string WebApp::CartJson(const Session& session) {
    if (session.cart == nullptr) return "null";
    const Reader& reader = *session.cart->GetBorrower();
    Json::Array books;
    for (const Book* book : session.cart->GetBorrowBooks()) books.Raw(WebJson::FromBook(*book));
    return Json::Object()
        .Text("readerId", reader.GetID())
        .Text("readerName", reader.GetName())
        .Number("remaining", reader.GetMaxBorrowAmount() - reader.GetCurrBorrowAmount())
        .Bool("canUndo", session.cart->CanUndoCartAction())
        .Raw("books", books.Str())
        .Str();
}

std::string WebApp::Cart(const HttpRequest&, Session& session) {
    return Json::Object().Bool("ok", true).Raw("cart", CartJson(session)).Str();
}

std::string WebApp::CartAdd(const HttpRequest& request, Session& session) {
    if (session.cart == nullptr) return ResultJson(NoCart());
    Book* book = this->library.FindBook(request.Param("id"));
    if (book == nullptr) {
        return ResultJson(OperationResult::Fail("[LỖI] Không tìm thấy sách " + request.Param("id") + "!"));
    }
    const OperationResult result = session.cart->AddBook(book);
    if (!result.success) return ResultJson(result);
    session.touchedBooks.insert(book);
    return ResultJson(OperationResult::Ok("[THÀNH CÔNG] Đã thêm [" + book->GetID() + "] vào giỏ."));
}

std::string WebApp::CartRemove(const HttpRequest& request, Session& session) {
    if (session.cart == nullptr) return ResultJson(NoCart());
    // Tìm theo mã thay vì STT: danh sách trên màn hình có thể đã cũ.
    const Book* book = this->library.FindBook(request.Param("id"));
    const std::vector<Book*>& books = session.cart->GetBorrowBooks();
    for (std::size_t i = 0; i < books.size(); ++i) {
        if (books[i] != book) continue;
        const OperationResult result = session.cart->RemoveBook(static_cast<int>(i) + 1);
        if (!result.success) return ResultJson(result);
        return ResultJson(OperationResult::Ok("[THÀNH CÔNG] Đã bỏ [" + book->GetID() + "] khỏi giỏ."));
    }
    return ResultJson(OperationResult::Fail("[LỖI] Sách này không có trong giỏ!"));
}

std::string WebApp::CartUndo(const HttpRequest&, Session& session) {
    if (session.cart == nullptr) return ResultJson(NoCart());
    return ResultJson(session.cart->UndoLastCartAction());
}

std::string WebApp::CartClear(const HttpRequest&, Session& session) {
    if (session.cart == nullptr) return ResultJson(NoCart());
    if (session.cart->GetBorrowBooks().empty()) {
        return ResultJson(OperationResult::Ok("[HỆ THỐNG] Giỏ sách vốn đã trống!"));
    }
    ReleaseCart(session);
    return ResultJson(OperationResult::Ok("[HỆ THỐNG] Đã dọn sạch toàn bộ giỏ sách hiện tại!"));
}

std::string WebApp::CartSend(const HttpRequest&, Session& session) {
    const OperationResult result = session.cart->SendToLibrary(this->library, SlipStatus::WaitingForPickup);
    if (!result.success) return ResultJson(result);

    session.cart = std::make_shared<BorrowingSlip>(session.reader);
    session.touchedBooks.clear();
    return ResultJson(result);
}

std::string WebApp::History(const HttpRequest& request, Session& session) {
    int limit = 5;
    if (!DomainUtils::TryParseInt(request.Param("limit"), limit) || limit <= 0) limit = 5;
    Json::Array slips;
    for (const auto& slip : this->library.GetReaderHistory(session.reader->GetID(), limit)) {
        slips.Raw(WebJson::FromSlip(*slip));
    }
    return Json::Object().Bool("ok", true).Raw("slips", slips.Str()).Str();
}

// ===================== Thủ thư lập phiếu tại quầy =====================

std::string WebApp::CounterStart(const HttpRequest& request, Session& session) {
    if (session.cart != nullptr) {
        return ResultJson(OperationResult::Fail("[LỖI] Đang lập dở một phiếu, hãy hoàn tất hoặc hủy phiếu đó trước!"));
    }
    Reader* reader = this->library.FindReader(request.Param("id"));
    if (reader == nullptr) {
        return ResultJson(OperationResult::Fail("[LỖI] Không tìm thấy độc giả " + request.Param("id") + "!"));
    }
    session.cart = std::make_shared<BorrowingSlip>(reader);
    return ResultJson(OperationResult::Ok("[HỆ THỐNG] Đang lập phiếu cho " + reader->GetName() + "."));
}

std::string WebApp::CounterFinish(const HttpRequest&, Session& session) {
    if (session.cart == nullptr) return ResultJson(NoCart());
    const OperationResult sent = session.cart->SendToLibrary(this->library, SlipStatus::WaitingForPickup);
    if (!sent.success) return ResultJson(sent);

    const std::string slipId = session.cart->GetID();
    session.cart.reset();
    session.touchedBooks.clear();

    const OperationResult handed = this->library.HandoverSlip(slipId, session.librarian);
    if (handed.success) return ResultJson(handed);
    return ResultJson(OperationResult::Fail(
        handed.message + " Phiếu #" + slipId + " đã được lưu ở trạng thái chờ nhận sách."));
}

std::string WebApp::CounterCancel(const HttpRequest&, Session& session) {
    if (session.cart == nullptr) return ResultJson(NoCart());
    ReleaseCart(session);
    session.cart.reset();
    return ResultJson(OperationResult::Ok("[HỆ THỐNG] Đã hủy tạo phiếu mượn!"));
}
