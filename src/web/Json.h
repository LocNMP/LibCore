#ifndef WEB_JSON_H
#define WEB_JSON_H

// Giao diện web (tùy chọn): ghép chuỗi JSON để trả về cho trình duyệt (chỉ ghi, không đọc JSON).

#include <string>

namespace Json {
    // Bọc chuỗi trong dấu nháy và thoát ký tự đặc biệt.
    std::string Quote(const std::string& text);

    class Object {
    private:
        std::string text;
        void Key(const std::string& key);

    public:
        Object& Text(const std::string& key, const std::string& value);
        Object& Number(const std::string& key, long long value);
        Object& Bool(const std::string& key, bool value);
        Object& Raw(const std::string& key, const std::string& json);   // value đã là JSON
        std::string Str() const { return "{" + this->text + "}"; }
    };

    class Array {
    private:
        std::string text;

    public:
        Array& Raw(const std::string& json);
        std::string Str() const { return "[" + this->text + "]"; }
    };
}

#endif
