// Phụ trách: TV2



// TODO(TV2): cài đặt các hàm xử lý chuỗi UTF-8 thuần C++17 (không dùng <windows.h>).


// Phụ trách: TV2

#include "domain/common/DomainUtils.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <limits>
#include <sstream>
#include <utility>

namespace DomainUtils
{
    namespace
    {
        // Complete Vietnamese UTF-8 lowercase <-> uppercase table (portable, zero OS dependency).
        const std::vector<std::pair<std::string, std::string>>& VietnameseCasePairs()
        {
            static const std::vector<std::pair<std::string, std::string>> pairs = {
                {"à","À"},{"á","Á"},{"ả","Ả"},{"ã","Ã"},{"ạ","Ạ"},
                {"ă","Ă"},{"ằ","Ằ"},{"ắ","Ắ"},{"ẳ","Ẳ"},{"ẵ","Ẵ"},{"ặ","Ặ"},
                {"â","Â"},{"ầ","Ầ"},{"ấ","Ấ"},{"ẩ","Ẩ"},{"ẫ","Ẫ"},{"ậ","Ậ"},
                {"đ","Đ"},
                {"è","È"},{"é","É"},{"ẻ","Ẻ"},{"ẽ","Ẽ"},{"ẹ","Ẹ"},
                {"ê","Ê"},{"ề","Ề"},{"ế","Ế"},{"ể","Ể"},{"ễ","Ễ"},{"ệ","Ệ"},
                {"ì","Ì"},{"í","Í"},{"ỉ","Ỉ"},{"ĩ","Ĩ"},{"ị","Ị"},
                {"ò","Ò"},{"ó","Ó"},{"ỏ","Ỏ"},{"õ","Õ"},{"ọ","Ọ"},
                {"ô","Ô"},{"ồ","Ồ"},{"ố","Ố"},{"ổ","Ổ"},{"ỗ","Ỗ"},{"ộ","Ộ"},
                {"ơ","Ơ"},{"ờ","Ờ"},{"ớ","Ớ"},{"ở","Ở"},{"ỡ","Ỡ"},{"ợ","Ợ"},
                {"ù","Ù"},{"ú","Ú"},{"ủ","Ủ"},{"ũ","Ũ"},{"ụ","Ụ"},
                {"ư","Ư"},{"ừ","Ừ"},{"ứ","Ứ"},{"ử","Ử"},{"ữ","Ữ"},{"ự","Ự"},
                {"ỳ","Ỳ"},{"ý","Ý"},{"ỷ","Ỷ"},{"ỹ","Ỹ"},{"ỵ","Ỵ"}
            };
            return pairs;
        }

        void ReplaceAll(std::string& str, const std::string& from, const std::string& to)
        {
            size_t pos = 0;
            while ((pos = str.find(from, pos)) != std::string::npos)
            {
                str.replace(pos, from.size(), to);
                pos += to.size();
            }
        }
    }

    std::string Trim(const std::string& s)
    {
        size_t start = 0;
        while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start])))
        {
            start++;
        }
        size_t end = s.size();
        while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1])))
        {
            end--;
        }
        return s.substr(start, end - start);
    }

    bool IsNullOrWhiteSpace(const std::string& s)
    {
        for (char c : s)
        {
            if (!std::isspace(static_cast<unsigned char>(c))) return false;
        }
        return true;
    }

    std::string ToUpperUtf8(const std::string& s)
    {
        std::string result = s;
        for (char& c : result)
        {
            if (static_cast<unsigned char>(c) < 128)
            {
                c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            }
        }
        for (const auto& p : VietnameseCasePairs())
        {
            ReplaceAll(result, p.first, p.second);
        }
        return result;
    }

    std::string ToLowerUtf8(const std::string& s)
    {
        std::string result = s;
        for (char& c : result)
        {
            if (static_cast<unsigned char>(c) < 128)
            {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
        }
        for (const auto& p : VietnameseCasePairs())
        {
            ReplaceAll(result, p.second, p.first);
        }
        return result;
    }

    bool StartsWith(const std::string& s, const std::string& prefix)
    {
        return prefix.size() <= s.size() && s.compare(0, prefix.size(), prefix) == 0;
    }

    bool Contains(const std::string& s, char ch)
    {
        return s.find(ch) != std::string::npos;
    }

    bool Contains(const std::string& s, const std::string& sub)
    {
        return s.find(sub) != std::string::npos;
    }

    bool AllDigits(const std::string& s)
    {
        if (s.empty()) return false;
        for (char c : s)
        {
            if (!std::isdigit(static_cast<unsigned char>(c))) return false;
        }
        return true;
    }

    std::vector<std::string> Split(const std::string& s, char delim)
    {
        std::vector<std::string> parts;
        size_t start = 0;
        while (true)
        {
            size_t pos = s.find(delim, start);
            if (pos == std::string::npos)
            {
                parts.push_back(s.substr(start));
                break;
            }
            parts.push_back(s.substr(start, pos - start));
            start = pos + 1;
        }
        return parts;
    }

    std::string RemoveQuote(const std::string& text)
    {
        std::string s = Trim(text);
        size_t start = 0;
        while (start < s.size() && s[start] == '\'') start++;
        size_t end = s.size();
        while (end > start && s[end - 1] == '\'') end--;
        return s.substr(start, end - start);
    }

    std::string FormatNumber(long long value)
    {
        bool negative = value < 0;
        unsigned long long absVal = negative
            ? static_cast<unsigned long long>(-(value + 1)) + 1ULL
            : static_cast<unsigned long long>(value);
        std::string digits = std::to_string(absVal);
        std::string formatted;
        int count = 0;
        for (int i = static_cast<int>(digits.size()) - 1; i >= 0; i--)
        {
            if (count > 0 && count % 3 == 0) formatted.push_back(',');
            formatted.push_back(digits[i]);
            count++;
        }
        if (negative) formatted.push_back('-');
        std::reverse(formatted.begin(), formatted.end());
        return formatted;
    }

    std::string ZeroPad(int value, int width)
    {
        std::ostringstream oss;
        oss << std::setfill('0') << std::setw(width) << value;
        return oss.str();
    }

    int Utf8Length(const std::string& s)
    {
        int count = 0;
        for (char c : s)
        {
            if ((static_cast<unsigned char>(c) & 0xC0) != 0x80) count++;
        }
        return count;
    }

    std::string PadRightUtf8(const std::string& s, int totalWidth)
    {
        int len = Utf8Length(s);
        if (len >= totalWidth) return s;
        return s + std::string(static_cast<size_t>(totalWidth - len), ' ');
    }

    void StripUtf8Bom(std::string& s)
    {
        if (s.size() >= 3 &&
            static_cast<unsigned char>(s[0]) == 0xEF &&
            static_cast<unsigned char>(s[1]) == 0xBB &&
            static_cast<unsigned char>(s[2]) == 0xBF)
        {
            s.erase(0, 3);
        }
    }

    void StripTrailingCR(std::string& s)
    {
        if (!s.empty() && s.back() == '\r') s.pop_back();
    }

    bool TryParseInt(const std::string& s, int& out)
    {
        std::string trimmed = Trim(s);
        if (trimmed.empty()) return false;
        try
        {
            size_t idx = 0;
            long long val = std::stoll(trimmed, &idx);
            if (idx != trimmed.size()) return false;
            if (val < std::numeric_limits<int>::min() || val > std::numeric_limits<int>::max()) return false;
            out = static_cast<int>(val);
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    bool TryParseLongLong(const std::string& s, long long& out)
    {
        std::string trimmed = Trim(s);
        if (trimmed.empty()) return false;
        try
        {
            size_t idx = 0;
            long long val = std::stoll(trimmed, &idx);
            if (idx != trimmed.size()) return false;
            out = val;
            return true;
        }
        catch (...)
        {
            return false;
        }
    }
}
