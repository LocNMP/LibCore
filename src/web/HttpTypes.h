#ifndef WEB_HTTP_TYPES_H
#define WEB_HTTP_TYPES_H

// Giao diện web (tùy chọn): kiểu dữ liệu của một yêu cầu / phản hồi HTTP.

#include <map>
#include <string>

struct HttpRequest {
    std::string method;                          // "GET", "POST"
    std::string path;                            // "/api/books"
    std::map<std::string, std::string> headers;  // tên header viết thường
    std::map<std::string, std::string> params;   // tham số từ query string và thân form

    // Trả về chuỗi rỗng nếu không có.
    std::string Header(const std::string& name) const;
    std::string Param(const std::string& name) const;
};

struct HttpResponse {
    int status = 200;
    std::string contentType = "application/json; charset=utf-8";
    std::string body;
};

#endif
