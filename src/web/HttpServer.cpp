// Giao diện web (tùy chọn): máy chủ HTTP/1.1 tối giản.
// File DUY NHẤT của phần web dùng socket của hệ điều hành.

#include "web/HttpServer.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <iterator>
#include <list>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <csignal>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

namespace {
#ifdef _WIN32
    using SocketHandle = SOCKET;
    const SocketHandle InvalidSocket = INVALID_SOCKET;
    void CloseHandle_(SocketHandle s) { closesocket(s); }

    // RAII: khởi tạo và dọn dẹp Winsock.
    struct SocketLibrary {
        SocketLibrary() {
            WSADATA data;
            if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
                throw std::runtime_error("Không khởi tạo được Winsock!");
            }
        }
        ~SocketLibrary() { WSACleanup(); }
        SocketLibrary(const SocketLibrary&) = delete;
        SocketLibrary& operator=(const SocketLibrary&) = delete;
    };
#else
    using SocketHandle = int;
    const SocketHandle InvalidSocket = -1;
    void CloseHandle_(SocketHandle s) { close(s); }

    struct SocketLibrary {
        SocketLibrary() { std::signal(SIGPIPE, SIG_IGN); }   // trình duyệt ngắt giữa chừng không làm tắt server
    };
#endif

    // RAII: sở hữu đúng một socket, tự đóng khi ra khỏi scope.
    class Socket {
    private:
        SocketHandle handle;

    public:
        explicit Socket(SocketHandle h) : handle(h) {}
        ~Socket() {
            if (this->handle != InvalidSocket) CloseHandle_(this->handle);
        }
        Socket(const Socket&) = delete;
        Socket& operator=(const Socket&) = delete;

        SocketHandle Get() const { return this->handle; }
        bool IsValid() const { return this->handle != InvalidSocket; }
    };

    using SteadyTime = std::chrono::steady_clock::time_point;

    struct Client {
        Socket socket;
        std::string buffer;
        SteadyTime openedAt;

        Client(SocketHandle h, SteadyTime now) : socket(h), openedAt(now) {}
    };

    const std::size_t MaxRequestBytes = 64 * 1024;
    const std::size_t MaxClients = 50;               // FD_SETSIZE trên Windows là 64
    const std::chrono::seconds ClientTimeout(10);

    std::string ToLowerAscii(std::string text) {
        std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
        return text;
    }

    std::string TrimSpaces(const std::string& text) {
        const std::size_t first = text.find_first_not_of(" \t");
        if (first == std::string::npos) return "";
        return text.substr(first, text.find_last_not_of(" \t") - first + 1);
    }

    void ParseForm(const std::string& text, std::map<std::string, std::string>& out) {
        std::size_t start = 0;
        while (start < text.size()) {
            std::size_t end = text.find('&', start);
            if (end == std::string::npos) end = text.size();
            const std::string pair = text.substr(start, end - start);
            const std::size_t eq = pair.find('=');
            const std::string key = HttpServer::UrlDecode(pair.substr(0, eq));
            if (!key.empty()) {
                out[key] = (eq == std::string::npos) ? "" : HttpServer::UrlDecode(pair.substr(eq + 1));
            }
            start = end + 1;
        }
    }

    // Trả về false nếu Content-Length không hợp lệ.
    bool ReadContentLength(const HttpRequest& request, std::size_t& length) {
        const std::string text = request.Header("content-length");
        length = 0;
        if (text.empty()) return true;
        if (text.size() > 7 || text.find_first_not_of("0123456789") != std::string::npos) return false;
        length = static_cast<std::size_t>(std::strtoul(text.c_str(), nullptr, 10));
        return true;
    }

    const char* ReasonPhrase(int status) {
        switch (status) {
            case 200: return "OK";
            case 400: return "Bad Request";
            case 401: return "Unauthorized";
            case 403: return "Forbidden";
            case 404: return "Not Found";
            case 405: return "Method Not Allowed";
            case 413: return "Payload Too Large";
            default:  return "Internal Server Error";
        }
    }

    std::string Serialize(const HttpResponse& response) {
        std::string text = "HTTP/1.1 " + std::to_string(response.status) + " " + ReasonPhrase(response.status) + "\r\n";
        text += "Content-Type: " + response.contentType + "\r\n";
        text += "Content-Length: " + std::to_string(response.body.size()) + "\r\n";
        text += "Connection: close\r\n";
        text += "Cache-Control: no-store\r\n";
        text += "X-Content-Type-Options: nosniff\r\n";
        text += "Content-Security-Policy: default-src 'self'; img-src 'self' data:; frame-ancestors 'none'\r\n\r\n";
        return text + response.body;
    }

    HttpResponse PlainError(int status, const std::string& message) {
        HttpResponse response;
        response.status = status;
        response.contentType = "text/plain; charset=utf-8";
        response.body = message;
        return response;
    }

    void SendAll(SocketHandle socket, const std::string& data) {
        std::size_t sent = 0;
        while (sent < data.size()) {
            const std::size_t chunk = std::min<std::size_t>(data.size() - sent, 64 * 1024);
            const auto n = send(socket, data.data() + sent, static_cast<int>(chunk), 0);
            if (n <= 0) return;   // trình duyệt đã ngắt kết nối
            sent += static_cast<std::size_t>(n);
        }
    }

    void SetSendTimeout(SocketHandle socket) {
#ifdef _WIN32
        const DWORD timeout = 5000;
        setsockopt(socket, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
#else
        timeval timeout{};
        timeout.tv_sec = 5;
        setsockopt(socket, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
#endif
    }

    void OpenListener(SocketHandle socket, int port) {
        const int on = 1;
#ifdef _WIN32
        // Không cho chương trình khác chiếm chung cổng.
        setsockopt(socket, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&on), sizeof(on));
#else
        setsockopt(socket, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
#endif
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(static_cast<unsigned short>(port));
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (bind(socket, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0 ||
            listen(socket, 16) != 0) {
            throw std::runtime_error("Không mở được cổng " + std::to_string(port) +
                                     " (có thể chương trình khác đang dùng). Hãy thử cổng khác!");
        }
    }
}

std::string HttpRequest::Header(const std::string& name) const {
    const auto it = this->headers.find(name);
    return it == this->headers.end() ? "" : it->second;
}

std::string HttpRequest::Param(const std::string& name) const {
    const auto it = this->params.find(name);
    return it == this->params.end() ? "" : it->second;
}

HttpServer::HttpServer(int portNumber, Handler requestHandler)
    : port(portNumber), handler(std::move(requestHandler)) {
    if (portNumber < 1 || portNumber > 65535) {
        throw std::invalid_argument("Cổng phải nằm trong khoảng 1 đến 65535!");
    }
}

std::string HttpServer::UrlDecode(const std::string& text) {
    std::string result;
    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '+') {
            result += ' ';
        } else if (text[i] == '%' && i + 2 < text.size() &&
                   std::isxdigit(static_cast<unsigned char>(text[i + 1])) &&
                   std::isxdigit(static_cast<unsigned char>(text[i + 2]))) {
            result += static_cast<char>(std::strtol(text.substr(i + 1, 2).c_str(), nullptr, 16));
            i += 2;
        } else {
            result += text[i];
        }
    }
    return result;
}

bool HttpServer::ParseRequest(const std::string& raw, std::size_t headerEnd, HttpRequest& out) {
    std::size_t lineEnd = raw.find("\r\n");
    const std::string requestLine = raw.substr(0, lineEnd);
    const std::size_t firstSpace = requestLine.find(' ');
    const std::size_t secondSpace = requestLine.find(' ', firstSpace + 1);
    if (firstSpace == std::string::npos || secondSpace == std::string::npos) return false;

    out.method = requestLine.substr(0, firstSpace);
    const std::string target = requestLine.substr(firstSpace + 1, secondSpace - firstSpace - 1);
    const std::size_t question = target.find('?');
    out.path = UrlDecode(target.substr(0, question));
    if (question != std::string::npos) ParseForm(target.substr(question + 1), out.params);

    while (lineEnd < headerEnd) {
        const std::size_t start = lineEnd + 2;
        lineEnd = raw.find("\r\n", start);
        const std::string line = raw.substr(start, lineEnd - start);
        const std::size_t colon = line.find(':');
        if (colon == std::string::npos) return false;
        out.headers[ToLowerAscii(line.substr(0, colon))] = TrimSpaces(line.substr(colon + 1));
    }
    return true;
}

// Chặn trang web lạ mượn trình duyệt của người dùng để gọi vào server này.
bool HttpServer::IsLocalRequest(const HttpRequest& request) const {
    const std::string suffix = ":" + std::to_string(this->port);
    const std::string host = request.Header("host");
    if (host != "127.0.0.1" + suffix && host != "localhost" + suffix) return false;
    const std::string origin = request.Header("origin");
    return origin.empty() || origin == "http://" + host;
}

std::string HttpServer::Respond(const std::string& raw, std::size_t headerEnd) const {
    HttpRequest request;
    if (!ParseRequest(raw, headerEnd, request)) return Serialize(PlainError(400, "Yêu cầu không hợp lệ."));
    if (!this->IsLocalRequest(request)) return Serialize(PlainError(403, "Chỉ nhận yêu cầu từ chính máy này."));
    if (request.method != "GET" && request.method != "POST") {
        return Serialize(PlainError(405, "Chỉ hỗ trợ GET và POST."));
    }
    ParseForm(raw.substr(headerEnd + 4), request.params);
    return Serialize(this->handler(request));
}

void HttpServer::Run(const std::atomic<bool>& stopFlag, const std::function<void()>& onReady) {
    const SocketLibrary library;
    const Socket listener(socket(AF_INET, SOCK_STREAM, 0));
    if (!listener.IsValid()) throw std::runtime_error("Không tạo được socket!");
    OpenListener(listener.Get(), this->port);
    onReady();

    // Trình duyệt hay mở sẵn kết nối mà chưa gửi gì. Dùng select để một kết nối im lặng
    // không chặn các kết nối khác, dù chỉ có một luồng.
    std::list<Client> clients;
    while (!stopFlag) {
        fd_set readable;
        FD_ZERO(&readable);
        SocketHandle highest = 0;
        const auto watch = [&](SocketHandle s) {
            FD_SET(s, &readable);
            highest = std::max(highest, s);
        };
        if (clients.size() < MaxClients) watch(listener.Get());
        for (const Client& client : clients) watch(client.socket.Get());

        timeval timeout{};
        timeout.tv_usec = 300 * 1000;   // thức dậy đều đặn để kiểm tra stopFlag
        if (select(static_cast<int>(highest) + 1, &readable, nullptr, nullptr, &timeout) < 0) continue;

        const SteadyTime now = std::chrono::steady_clock::now();
        for (auto it = clients.begin(); it != clients.end();) {
            bool finished = now - it->openedAt > ClientTimeout;
            if (FD_ISSET(it->socket.Get(), &readable)) {
                char chunk[8192];
                const auto n = recv(it->socket.Get(), chunk, static_cast<int>(sizeof(chunk)), 0);
                if (n <= 0) {
                    finished = true;
                } else {
                    it->buffer.append(chunk, static_cast<std::size_t>(n));
                    const std::size_t headerEnd = it->buffer.find("\r\n\r\n");
                    HttpRequest head;
                    std::size_t length = 0;
                    if (it->buffer.size() > MaxRequestBytes) {
                        SendAll(it->socket.Get(), Serialize(PlainError(413, "Yêu cầu quá lớn.")));
                        finished = true;
                    } else if (headerEnd != std::string::npos) {
                        if (!ParseRequest(it->buffer, headerEnd, head) || !ReadContentLength(head, length)) {
                            SendAll(it->socket.Get(), Serialize(PlainError(400, "Yêu cầu không hợp lệ.")));
                            finished = true;
                        } else if (it->buffer.size() >= headerEnd + 4 + length) {
                            SendAll(it->socket.Get(), this->Respond(it->buffer, headerEnd));
                            finished = true;
                        }
                    }
                }
            }
            it = finished ? clients.erase(it) : std::next(it);
        }

        if (FD_ISSET(listener.Get(), &readable)) {
            const SocketHandle accepted = accept(listener.Get(), nullptr, nullptr);
            if (accepted != InvalidSocket) {
                SetSendTimeout(accepted);
                clients.emplace_back(accepted, now);
            }
        }
    }
}
