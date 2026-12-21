#ifndef WEB_HTTP_SERVER_H
#define WEB_HTTP_SERVER_H

// Giao diện web (tùy chọn): máy chủ HTTP/1.1 tối giản, không dùng thư viện ngoài.

#include "web/HttpTypes.h"

#include <atomic>
#include <functional>
#include <string>

// Chỉ biết HTTP, không biết gì về thư viện sách.
//   - Chỉ nghe trên 127.0.0.1: máy khác trong mạng không truy cập được.
//   - Chạy MỘT luồng, xử lý lần lượt từng yêu cầu: Domain không cần khóa (mutex).
class HttpServer {
public:
    using Handler = std::function<HttpResponse(const HttpRequest&)>;

    HttpServer(int port, Handler handler);

    // Chạy đến khi stopFlag = true. Ném std::runtime_error nếu không mở được cổng.
    void Run(const std::atomic<bool>& stopFlag, const std::function<void()>& onReady);

    // Hai hàm thuần, tách riêng để dễ đọc và dễ kiểm thử.
    static std::string UrlDecode(const std::string& text);
    static bool ParseRequest(const std::string& raw, std::size_t headerEnd, HttpRequest& out);

private:
    int port;
    Handler handler;

    bool IsLocalRequest(const HttpRequest& request) const;
    std::string Respond(const std::string& raw, std::size_t headerEnd) const;
};

#endif
