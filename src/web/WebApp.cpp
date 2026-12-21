// Giao diện web (tùy chọn): định tuyến, phiên đăng nhập, file giao diện, tra cứu sách.

#include "web/WebApp.h"
#include "web/Json.h"
#include "web/WebJson.h"

#include "domain/common/DomainUtils.h"

#include <algorithm>
#include <exception>
#include <fstream>
#include <iterator>
#include <random>
#include <stdexcept>
#include <utility>

namespace {
    // Trang web hỏi thông báo vài giây một lần, nên phiên im lặng lâu nghĩa là tab đã đóng.
    const std::chrono::minutes SessionTimeout(10);
    const int BooksPerPage = 20;

    // Console không gõ được ký tự điều khiển; web thì có thể gửi lên (ví dụ xuống dòng) và làm hỏng dòng CSV.
    bool HasControlCharacter(const HttpRequest& request) {
        for (const auto& [name, value] : request.params) {
            for (const char ch : value) {
                const unsigned char code = static_cast<unsigned char>(ch);
                if (code < 0x20 || code == 0x7F) return true;
            }
        }
        return false;
    }

    HttpResponse JsonResponse(int status, const std::string& body) {
        HttpResponse response;
        response.status = status;
        response.body = body;
        return response;
    }
}

WebApp::WebApp(Library& lib, IStorage& store, const WebNotifier& webNotifier, const std::string& webDir)
    : library(lib), storage(store), notifier(webNotifier), webDirectory(webDir) {
    this->RegisterRoutes();
}

void WebApp::RegisterRoutes() {
    this->routes = {
        // Chung
        { "POST /api/logout",         { Access::Both, false, &WebApp::Logout } },
        { "GET /api/me",              { Access::Both, false, &WebApp::Me } },
        { "GET /api/events",          { Access::Both, false, &WebApp::Events } },
        { "GET /api/books",           { Access::Both, false, &WebApp::SearchBooks } },
        { "GET /api/book",            { Access::Both, false, &WebApp::BookDetails } },
        // Giỏ sách: độc giả đặt trước, hoặc thủ thư lập phiếu tại quầy
        { "GET /api/cart",            { Access::Both, false, &WebApp::Cart } },
        { "POST /api/cart/add",       { Access::Both, false, &WebApp::CartAdd } },
        { "POST /api/cart/remove",    { Access::Both, false, &WebApp::CartRemove } },
        { "POST /api/cart/undo",      { Access::Both, false, &WebApp::CartUndo } },
        { "POST /api/cart/clear",     { Access::Both, false, &WebApp::CartClear } },
        { "POST /api/cart/send",      { Access::Reader, true, &WebApp::CartSend } },
        { "GET /api/history",         { Access::Reader, false, &WebApp::History } },
        { "POST /api/counter/start",  { Access::Librarian, false, &WebApp::CounterStart } },
        { "POST /api/counter/finish", { Access::Librarian, true, &WebApp::CounterFinish } },
        { "POST /api/counter/cancel", { Access::Librarian, false, &WebApp::CounterCancel } },
        // Thủ thư
        { "GET /api/slips",           { Access::Librarian, false, &WebApp::Slips } },
        { "POST /api/slip/handover",  { Access::Librarian, true, &WebApp::SlipHandover } },
        { "POST /api/slip/cancel",    { Access::Librarian, true, &WebApp::SlipCancel } },
        { "POST /api/slip/return",    { Access::Librarian, true, &WebApp::SlipReturn } },
        { "POST /api/penalty",        { Access::Librarian, true, &WebApp::CollectPenalty } },
        { "GET /api/readers",         { Access::Librarian, false, &WebApp::Readers } },
        { "GET /api/reader",          { Access::Librarian, false, &WebApp::ReaderDetails } },
        { "POST /api/reader/add",     { Access::Librarian, true, &WebApp::ReaderAdd } },
        { "POST /api/reader/phone",   { Access::Librarian, true, &WebApp::ReaderPhone } },
        { "POST /api/reader/remove",  { Access::Librarian, true, &WebApp::ReaderRemove } },
        { "GET /api/overdue",         { Access::Librarian, false, &WebApp::Overdue } },
        { "GET /api/debtors",         { Access::Librarian, false, &WebApp::Debtors } },
        { "GET /api/stats",           { Access::Librarian, false, &WebApp::Stats } },
        { "GET /api/borrowed",        { Access::Librarian, false, &WebApp::BorrowedBooks } },
        { "POST /api/book/add",       { Access::Librarian, true, &WebApp::BookAdd } },
        { "POST /api/book/location",  { Access::Librarian, true, &WebApp::BookLocation } },
        { "POST /api/book/status",    { Access::Librarian, true, &WebApp::BookChangeStatus } },
        { "POST /api/book/remove",    { Access::Librarian, true, &WebApp::BookRemove } },
        { "GET /api/report",          { Access::Librarian, false, &WebApp::Report } },
    };
}

std::string WebApp::ResultJson(const OperationResult& result) {
    return Json::Object().Bool("ok", result.success).Text("message", result.message).Str();
}

HttpResponse WebApp::Handle(const HttpRequest& request) {
    this->CloseExpiredSessions();

    if (!DomainUtils::StartsWith(request.path, "/api/")) return this->ServeFile(request.path);
    try {
        if (HasControlCharacter(request)) {
            return JsonResponse(200, ResultJson(OperationResult::Fail("[LỖI] Dữ liệu chứa ký tự không hợp lệ!")));
        }
        const std::string key = request.method + " " + request.path;
        if (key == "POST /api/login") return this->Login(request);

        const auto route = this->routes.find(key);
        if (route == this->routes.end()) {
            return JsonResponse(404, ResultJson(OperationResult::Fail("[LỖI] Không có chức năng này!")));
        }
        return this->CallRoute(route->second, request);
    } catch (const std::invalid_argument& ex) {
        // Domain từ chối dữ liệu sai: lỗi của người nhập, không phải sự cố.
        return JsonResponse(200, ResultJson(OperationResult::Fail(std::string("[LỖI] ") + ex.what())));
    } catch (const std::exception& ex) {
        return JsonResponse(500, ResultJson(OperationResult::Fail(
            std::string("[LỖI] Thao tác không thực hiện được: ") + ex.what())));
    }
}

HttpResponse WebApp::ServeFile(const std::string& path) const {
    // Danh sách cố định: không ghép đường dẫn do người dùng gửi nên không đọc nhầm file khác trên máy.
    static const std::map<std::string, std::pair<std::string, std::string>> files = {
        { "/",          { "index.html", "text/html; charset=utf-8" } },
        { "/style.css", { "style.css", "text/css; charset=utf-8" } },
        { "/app.js",    { "app.js", "text/javascript; charset=utf-8" } },
    };

    HttpResponse response;
    response.status = 404;
    response.contentType = "text/plain; charset=utf-8";
    response.body = "Không tìm thấy trang.";

    const auto found = files.find(path);
    if (found == files.end()) return response;
    std::ifstream file(this->webDirectory + "/" + found->second.first, std::ios::binary);
    if (!file) return response;

    response.status = 200;
    response.contentType = found->second.second;
    response.body.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return response;
}

// ===================== Phiên đăng nhập =====================

std::string WebApp::NewToken() {
    static const char* const Hex = "0123456789abcdef";
    std::random_device device;
    std::string token;
    for (int i = 0; i < 32; ++i) token += Hex[device() % 16];
    return token;
}

HttpResponse WebApp::Login(const HttpRequest& request) {
    const std::string id = DomainUtils::Trim(request.Param("id"));
    Session session;
    session.lastSeen = std::chrono::steady_clock::now();
    std::string name;

    if (request.Param("role") == "librarian") {
        const OperationResult auth = this->library.AuthenticateLibrarian(id, session.librarian);
        if (!auth.success) return JsonResponse(200, ResultJson(auth));
        name = session.librarian->GetName();
    } else {
        session.reader = this->library.FindReader(id);
        if (session.reader == nullptr) {
            return JsonResponse(200, ResultJson(OperationResult::Fail(
                "[LỖI] Không tìm thấy độc giả có mã [" + id + "]! Đăng nhập thất bại.")));
        }
        session.cart = std::make_shared<BorrowingSlip>(session.reader);
        name = session.reader->GetName();
    }

    const std::string token = NewToken();
    this->sessions[token] = std::move(session);
    return JsonResponse(200, Json::Object()
        .Bool("ok", true)
        .Text("message", "[THÀNH CÔNG] Chào mừng " + name + "!")
        .Text("token", token)
        .Str());
}

HttpResponse WebApp::CallRoute(const Route& route, const HttpRequest& request) {
    const auto found = this->sessions.find(request.Header("x-session"));
    if (found == this->sessions.end()) {
        return JsonResponse(401, ResultJson(OperationResult::Fail("[HỆ THỐNG] Phiên đã hết hạn, hãy đăng nhập lại!")));
    }

    Session& session = found->second;
    session.lastSeen = std::chrono::steady_clock::now();

    const bool isLibrarian = session.librarian != nullptr;
    if ((route.access == Access::Librarian && !isLibrarian) || (route.access == Access::Reader && isLibrarian)) {
        return JsonResponse(403, ResultJson(OperationResult::Fail("[TỪ CHỐI] Bạn không có quyền dùng chức năng này!")));
    }
    // Giống LibrarianProgram::Run: hết ca trực thì tự động đăng xuất.
    if (isLibrarian && !session.librarian->CheckOnDuty(this->library.GetClock())) {
        const std::string shift = session.librarian->GetWorkShift().GetShiftInfo();
        ReleaseCart(session);
        this->sessions.erase(found);
        return JsonResponse(401, ResultJson(OperationResult::Fail(
            "[TỪ CHỐI] Đã hết ca trực (" + shift + "), tự động đăng xuất!")));
    }

    // Lưu ý: action có thể đóng chính phiên này (Logout), nên không dùng session sau dòng dưới.
    const std::string body = (this->*route.action)(request, session);
    if (route.savesData) this->storage.Save(this->library);
    return JsonResponse(200, body);
}

void WebApp::ReleaseCart(Session& session) {
    if (session.cart != nullptr) session.cart->ReaderReset();
    session.touchedBooks.clear();
}

void WebApp::CloseExpiredSessions() {
    const auto now = std::chrono::steady_clock::now();
    for (auto it = this->sessions.begin(); it != this->sessions.end();) {
        if (now - it->second.lastSeen > SessionTimeout) {
            ReleaseCart(it->second);
            it = this->sessions.erase(it);
        } else {
            ++it;
        }
    }
}

void WebApp::CloseAllSessions() {
    for (auto& entry : this->sessions) ReleaseCart(entry.second);
    this->sessions.clear();
}

std::string WebApp::Logout(const HttpRequest& request, Session& session) {
    ReleaseCart(session);
    this->sessions.erase(request.Header("x-session"));
    return ResultJson(OperationResult::Ok("[HỆ THỐNG] Đã đăng xuất!"));
}

// ===================== Thông tin chung =====================

std::string WebApp::Me(const HttpRequest&, Session& session) {
    const Person* person = session.reader;
    if (person == nullptr) person = session.librarian;
    return Json::Object()
        .Bool("ok", true)
        .Text("role", session.reader != nullptr ? "reader" : "librarian")
        .Text("id", person->GetID())
        .Text("name", person->GetName())
        .Text("library", this->library.GetName())
        .Text("today", this->library.GetClock().Today().ToString())
        .Raw("details", WebJson::FromDetails(person->GetDetails()))
        .Str();
}

std::string WebApp::Events(const HttpRequest& request, Session& session) {
    long long after = 0;
    if (!DomainUtils::TryParseLongLong(request.Param("after"), after)) after = 0;

    Json::Array events;
    for (const auto& [number, event] : this->notifier.GetEvents()) {
        if (number <= after) continue;
        // Độc giả chỉ thấy thông báo gửi cho mình.
        if (session.reader != nullptr && event.GetRecipientId() != session.reader->GetID()) continue;
        events.Raw(WebJson::FromEvent(number, event));
    }
    return Json::Object()
        .Bool("ok", true)
        .Number("last", this->notifier.GetLastNumber())
        .Raw("events", events.Str())
        .Str();
}

std::string WebApp::SearchBooks(const HttpRequest& request, Session& session) {
    std::vector<Book*> books = this->library.SearchBook(request.Param("q"));
    if (session.reader != nullptr) {
        // Giống ReaderProgram::SortBookByNameLength.
        std::stable_sort(books.begin(), books.end(), [](const Book* a, const Book* b) {
            return DomainUtils::Utf8Length(a->GetName()) < DomainUtils::Utf8Length(b->GetName());
        });
    }

    const int total = static_cast<int>(books.size());
    const int pages = std::max(1, (total + BooksPerPage - 1) / BooksPerPage);
    int page = 1;
    if (!DomainUtils::TryParseInt(request.Param("page"), page)) page = 1;
    page = std::min(std::max(page, 1), pages);

    Json::Array rows;
    const int end = std::min(total, page * BooksPerPage);
    for (int i = (page - 1) * BooksPerPage; i < end; ++i) {
        rows.Raw(WebJson::FromBook(*books[static_cast<std::size_t>(i)]));
    }
    return Json::Object()
        .Bool("ok", true)
        .Number("total", total)
        .Number("page", page)
        .Number("pages", pages)
        .Raw("books", rows.Str())
        .Str();
}

std::string WebApp::BookDetails(const HttpRequest& request, Session&) {
    const Book* book = this->library.FindBook(request.Param("id"));
    if (book == nullptr) {
        return ResultJson(OperationResult::Fail("[LỖI] Không tìm thấy sách " + request.Param("id") + "!"));
    }
    return Json::Object()
        .Bool("ok", true)
        .Raw("book", WebJson::FromBook(*book))
        .Raw("details", WebJson::FromDetails(book->GetDetails()))
        .Str();
}
