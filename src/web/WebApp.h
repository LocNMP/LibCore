#ifndef WEB_WEB_APP_H
#define WEB_WEB_APP_H

// Giao diện web (tùy chọn): tương đương ReaderProgram + LibrarianProgram nhưng cho trình duyệt.
// Chỉ là tầng giao diện: mọi luật nghiệp vụ vẫn nằm trong Domain, ở đây chỉ gọi và trả kết quả.

#include "domain/Library.h"
#include "domain/ports/IStorage.h"
#include "web/HttpTypes.h"
#include "web/WebNotifier.h"

#include <chrono>
#include <map>
#include <memory>
#include <set>
#include <string>

class WebApp {
private:
    // Một tab trình duyệt đã đăng nhập. Đúng một trong hai con trỏ reader / librarian khác null
    // (chỉ quan sát, Library sở hữu).
    struct Session {
        Reader* reader = nullptr;
        Librarian* librarian = nullptr;

        // Độc giả: giỏ đặt trước, luôn có. Thủ thư: phiếu đang lập tại quầy, null khi chưa lập.
        std::shared_ptr<BorrowingSlip> cart;
        // Mọi sách từng vào giỏ này, kể cả đã bỏ ra: lịch sử Undo có thể còn giữ Book* của chúng.
        std::set<const Book*> touchedBooks;

        std::chrono::steady_clock::time_point lastSeen;
    };

    enum class Access { Reader, Librarian, Both };

    using Action = std::string (WebApp::*)(const HttpRequest&, Session&);
    struct Route {
        Access access;
        bool savesData;   // true: ghi CSV ngay sau khi xử lý
        Action action;
    };

    Library& library;
    IStorage& storage;
    const WebNotifier& notifier;
    std::string webDirectory;
    std::map<std::string, Session> sessions;   // khóa: mã phiên ngẫu nhiên
    std::map<std::string, Route> routes;       // khóa: ví dụ "POST /api/cart/add"

    // ===== Khung chung (WebApp.cpp) =====
    void RegisterRoutes();
    HttpResponse ServeFile(const std::string& path) const;
    HttpResponse Login(const HttpRequest& request);
    HttpResponse CallRoute(const Route& route, const HttpRequest& request);
    void CloseExpiredSessions();
    static void ReleaseCart(Session& session);
    static std::string NewToken();
    static std::string ResultJson(const OperationResult& result);

    std::string Logout(const HttpRequest& request, Session& session);
    std::string Me(const HttpRequest& request, Session& session);
    std::string Events(const HttpRequest& request, Session& session);
    std::string SearchBooks(const HttpRequest& request, Session& session);
    std::string BookDetails(const HttpRequest& request, Session& session);

    // ===== Giỏ sách, Undo, lịch sử, lập phiếu tại quầy (WebAppCart.cpp) =====
    static std::string CartJson(const Session& session);
    std::string Cart(const HttpRequest& request, Session& session);
    std::string CartAdd(const HttpRequest& request, Session& session);
    std::string CartRemove(const HttpRequest& request, Session& session);
    std::string CartUndo(const HttpRequest& request, Session& session);
    std::string CartClear(const HttpRequest& request, Session& session);
    std::string CartSend(const HttpRequest& request, Session& session);
    std::string History(const HttpRequest& request, Session& session);
    std::string CounterStart(const HttpRequest& request, Session& session);
    std::string CounterFinish(const HttpRequest& request, Session& session);
    std::string CounterCancel(const HttpRequest& request, Session& session);

    // ===== Nghiệp vụ thủ thư (WebAppLibrarian.cpp) =====
    std::string Slips(const HttpRequest& request, Session& session);
    std::string SlipHandover(const HttpRequest& request, Session& session);
    std::string SlipCancel(const HttpRequest& request, Session& session);
    std::string SlipReturn(const HttpRequest& request, Session& session);
    std::string CollectPenalty(const HttpRequest& request, Session& session);
    std::string Readers(const HttpRequest& request, Session& session);
    std::string ReaderDetails(const HttpRequest& request, Session& session);
    std::string ReaderAdd(const HttpRequest& request, Session& session);
    std::string ReaderPhone(const HttpRequest& request, Session& session);
    std::string ReaderRemove(const HttpRequest& request, Session& session);
    std::string Overdue(const HttpRequest& request, Session& session);
    std::string Debtors(const HttpRequest& request, Session& session);
    std::string Stats(const HttpRequest& request, Session& session);
    std::string BorrowedBooks(const HttpRequest& request, Session& session);
    std::string BookAdd(const HttpRequest& request, Session& session);
    std::string BookLocation(const HttpRequest& request, Session& session);
    std::string BookChangeStatus(const HttpRequest& request, Session& session);
    std::string BookRemove(const HttpRequest& request, Session& session);
    std::string Report(const HttpRequest& request, Session& session);

public:
    WebApp(Library& lib, IStorage& store, const WebNotifier& webNotifier, const std::string& webDir);

    HttpResponse Handle(const HttpRequest& request);

    // Trả sách trong mọi giỏ chưa gửi về kệ. Gọi trước khi tắt chương trình.
    void CloseAllSessions();
};

#endif
