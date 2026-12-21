// Giao diện web (tùy chọn): ghép chuỗi JSON.

#include "web/Json.h"

namespace Json {
    std::string Quote(const std::string& text) {
        static const char* const Hex = "0123456789abcdef";
        std::string result = "\"";
        for (const char ch : text) {
            const unsigned char code = static_cast<unsigned char>(ch);
            if (ch == '"' || ch == '\\') {
                result += '\\';
                result += ch;
            } else if (ch == '\n') {
                result += "\\n";
            } else if (code < 0x20) {
                result += "\\u00";
                result += Hex[code >> 4];
                result += Hex[code & 0x0F];
            } else {
                result += ch;   // UTF-8 giữ nguyên
            }
        }
        return result + "\"";
    }

    void Object::Key(const std::string& key) {
        if (!this->text.empty()) this->text += ",";
        this->text += Quote(key) + ":";
    }

    Object& Object::Text(const std::string& key, const std::string& value) {
        return this->Raw(key, Quote(value));
    }

    Object& Object::Number(const std::string& key, long long value) {
        return this->Raw(key, std::to_string(value));
    }

    Object& Object::Bool(const std::string& key, bool value) {
        return this->Raw(key, value ? "true" : "false");
    }

    Object& Object::Raw(const std::string& key, const std::string& json) {
        this->Key(key);
        this->text += json;
        return *this;
    }

    Array& Array::Raw(const std::string& json) {
        if (!this->text.empty()) this->text += ",";
        this->text += json;
        return *this;
    }
}
