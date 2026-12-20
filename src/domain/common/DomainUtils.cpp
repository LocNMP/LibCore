// Phụ trách: TV2

#include "domain/common/DomainUtils.h"

// TODO(TV2): cài đặt các hàm xử lý chuỗi UTF-8 thuần C++17 (không dùng <windows.h>).


#include <charconv>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace DomainUtils
{
    namespace
    {
        bool IsAsciiWhiteSpace(unsigned char ch)
        {
            return ch == ' ' || ch == '\t' || ch == '\r' ||
                   ch == '\n' || ch == '\v' || ch == '\f';
        }

        // Giải mã 1 code point UTF-8 bắt đầu từ vị trí index.
        // Trả về true nếu hợp lệ (và cập nhật index sang byte tiếp theo sau ký tự đó).
        // Trả về false nếu gặp byte không hợp lệ (không tăng index).
        bool DecodeUtf8(const std::string& s, std::size_t& index, char32_t& codePoint)
        {
            const std::size_t n = s.size();
            const std::uint8_t b0 = static_cast<std::uint8_t>(s[index]);

            // 1 byte: 0xxxxxxx
            if (b0 < 0x80u)
            {
                codePoint = b0;
                index += 1;
                return true;
            }

            // 2 byte: 110xxxxx 10xxxxxx (chặn overlong 0xC0, 0xC1)
            if ((b0 & 0xE0u) == 0xC0u)
            {
                if (b0 < 0xC2u || index + 1 >= n)
                {
                    return false;
                }
                const std::uint8_t b1 = static_cast<std::uint8_t>(s[index + 1]);
                if ((b1 & 0xC0u) != 0x80u)
                {
                    return false;
                }
                codePoint = (static_cast<char32_t>(b0 & 0x1Fu) << 6) |
                            static_cast<char32_t>(b1 & 0x3Fu);
                index += 2;
                return true;
            }

            // 3 byte: 1110xxxx 10xxxxxx 10xxxxxx
            if ((b0 & 0xF0u) == 0xE0u)
            {
                if (index + 2 >= n)
                {
                    return false;
                }
                const std::uint8_t b1 = static_cast<std::uint8_t>(s[index + 1]);
                const std::uint8_t b2 = static_cast<std::uint8_t>(s[index + 2]);
                if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u)
                {
                    return false;
                }
                const char32_t cp = (static_cast<char32_t>(b0 & 0x0Fu) << 12) |
                                    (static_cast<char32_t>(b1 & 0x3Fu) << 6) |
                                    static_cast<char32_t>(b2 & 0x3Fu);
                // Chặn overlong và UTF-16 surrogate (U+D800..U+DFFF)
                if (cp < 0x0800u || (cp >= 0xD800u && cp <= 0xDFFFu))
                {
                    return false;
                }
                codePoint = cp;
                index += 3;
                return true;
            }

            // 4 byte: 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
            if ((b0 & 0xF8u) == 0xF0u)
            {
                if (b0 > 0xF4u || index + 3 >= n)
                {
                    return false;
                }
                const std::uint8_t b1 = static_cast<std::uint8_t>(s[index + 1]);
                const std::uint8_t b2 = static_cast<std::uint8_t>(s[index + 2]);
                const std::uint8_t b3 = static_cast<std::uint8_t>(s[index + 3]);
                if ((b1 & 0xC0u) != 0x80u ||
                    (b2 & 0xC0u) != 0x80u ||
                    (b3 & 0xC0u) != 0x80u)
                {
                    return false;
                }
                const char32_t cp = (static_cast<char32_t>(b0 & 0x07u) << 18) |
                                    (static_cast<char32_t>(b1 & 0x3Fu) << 12) |
                                    (static_cast<char32_t>(b2 & 0x3Fu) << 6) |
                                    static_cast<char32_t>(b3 & 0x3Fu);
                if (cp < 0x10000u || cp > 0x10FFFFu)
                {
                    return false;
                }
                codePoint = cp;
                index += 4;
                return true;
            }

            return false;
        }

        void AppendUtf8(std::string& out, char32_t cp)
        {
            if (cp <= 0x7Fu)
            {
                out.push_back(static_cast<char>(cp));
            }
            else if (cp <= 0x7FFu)
            {
                out.push_back(static_cast<char>(0xC0u | ((cp >> 6) & 0x1Fu)));
                out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
            }
            else if (cp <= 0xFFFFu)
            {
                out.push_back(static_cast<char>(0xE0u | ((cp >> 12) & 0x0Fu)));
                out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
                out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
            }
            else if (cp <= 0x10FFFFu)
            {
                out.push_back(static_cast<char>(0xF0u | ((cp >> 18) & 0x07u)));
                out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
                out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
                out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
            }
        }

        // Chuyển đổi HOA/thường cho ASCII, Latin-1 Supplement và đầy đủ tiếng Việt (Unicode NFC).
        char32_t ToUpperCodePoint(char32_t cp)
        {
            // ASCII: 'a'..'z' -> 'A'..'Z'
            if (cp >= 0x0061u && cp <= 0x007Au)
            {
                return cp - 0x20u;
            }

            // Latin-1 Supplement: à..þ (trừ ÷ U+00F7) -> À..Þ
            if (cp >= 0x00E0u && cp <= 0x00FEu && cp != 0x00F7u)
            {
                return cp - 0x20u;
            }

            // Tiếng Việt trong Latin Extended-A / Extended-B
            switch (cp)
            {
                case 0x0103u: return 0x0102u; // ă -> Ă
                case 0x0111u: return 0x0110u; // đ -> Đ
                case 0x0129u: return 0x0128u; // ĩ -> Ĩ
                case 0x0169u: return 0x0168u; // ũ -> Ũ
                case 0x01A1u: return 0x01A0u; // ơ -> Ơ
                case 0x01B0u: return 0x01AFu; // ư -> Ư
                default: break;
            }

            // Latin Extended Additional (khối nguyên âm tiếng Việt có dấu):
            // U+1EA0..U+1EF9 luân phiên chính xác chẵn = HOA, lẻ = thường
            if (cp >= 0x1EA0u && cp <= 0x1EF9u && (cp & 1u) != 0u)
            {
                return cp - 1u;
            }

            return cp;
        }

        char32_t ToLowerCodePoint(char32_t cp)
        {
            // ASCII: 'A'..'Z' -> 'a'..'z'
            if (cp >= 0x0041u && cp <= 0x005Au)
            {
                return cp + 0x20u;
            }

            // Latin-1 Supplement: À..Þ (trừ × U+00D7) -> à..þ
            if (cp >= 0x00C0u && cp <= 0x00DEu && cp != 0x00D7u)
            {
                return cp + 0x20u;
            }

            // Tiếng Việt trong Latin Extended-A / Extended-B
            switch (cp)
            {
                case 0x0102u: return 0x0103u; // Ă -> ă
                case 0x0110u: return 0x0111u; // Đ -> đ
                case 0x0128u: return 0x0129u; // Ĩ -> ĩ
                case 0x0168u: return 0x0169u; // Ũ -> ũ
                case 0x01A0u: return 0x01A1u; // Ơ -> ơ
                case 0x01AFu: return 0x01B0u; // Ư -> ư
                default: break;
            }

            // Latin Extended Additional: U+1EA0..U+1EF9 (chẵn = HOA -> +1 = thường)
            if (cp >= 0x1EA0u && cp <= 0x1EF9u && (cp & 1u) == 0u)
            {
                return cp + 1u;
            }

            return cp;
        }

        template <typename IntType>
        bool TryParseInteger(const std::string& s, IntType& out)
        {
            const std::string trimmed = Trim(s);
            if (trimmed.empty())
            {
                return false;
            }

            const char* first = trimmed.data();
            const char* last = trimmed.data() + trimmed.size();

            // std::from_chars không chấp nhận dấu '+' ở đầu
            if (*first == '+')
            {
                ++first;
                if (first == last || *first == '+' || *first == '-')
                {
                    return false;
                }
            }

            IntType value{};
            const std::from_chars_result result = std::from_chars(first, last, value);
            if (result.ec != std::errc{} || result.ptr != last)
            {
                return false;
            }

            out = value;
            return true;
        }
    } // namespace

    std::string Trim(const std::string& s)
    {
        std::size_t start = 0;
        const std::size_t len = s.size();

        while (start < len && IsAsciiWhiteSpace(static_cast<unsigned char>(s[start])))
        {
            ++start;
        }

        std::size_t end = len;
        while (end > start && IsAsciiWhiteSpace(static_cast<unsigned char>(s[end - 1])))
        {
            --end;
        }

        return s.substr(start, end - start);
    }

    bool IsNullOrWhiteSpace(const std::string& s)
    {
        for (char ch : s)
        {
            if (!IsAsciiWhiteSpace(static_cast<unsigned char>(ch)))
            {
                return false;
            }
        }
        return true;
    }

    std::string ToUpperUtf8(const std::string& s)
    {
        std::string result;
        result.reserve(s.size());

        std::size_t i = 0;
        while (i < s.size())
        {
            char32_t cp = 0;
            if (DecodeUtf8(s, i, cp))
            {
                AppendUtf8(result, ToUpperCodePoint(cp));
            }
            else
            {
                // Giữ nguyên byte không hợp lệ để không mất dữ liệu
                result.push_back(s[i]);
                ++i;
            }
        }

        return result;
    }

    std::string ToLowerUtf8(const std::string& s)
    {
        std::string result;
        result.reserve(s.size());

        std::size_t i = 0;
        while (i < s.size())
        {
            char32_t cp = 0;
            if (DecodeUtf8(s, i, cp))
            {
                AppendUtf8(result, ToLowerCodePoint(cp));
            }
            else
            {
                result.push_back(s[i]);
                ++i;
            }
        }

        return result;
    }

    bool StartsWith(const std::string& s, const std::string& prefix)
    {
        return s.size() >= prefix.size() &&
               s.compare(0, prefix.size(), prefix) == 0;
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
        if (s.empty())
        {
            return false;
        }

        for (char ch : s)
        {
            if (ch < '0' || ch > '9')
            {
                return false;
            }
        }
        return true;
    }

    std::vector<std::string> Split(const std::string& s, char delim)
    {
        std::vector<std::string> parts;
        std::size_t start = 0;

        while (true)
        {
            const std::size_t pos = s.find(delim, start);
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
        std::string result;
        result.reserve(text.size());

        for (char ch : text)
        {
            if (ch != '"')
            {
                result.push_back(ch);
            }
        }
        return result;
    }

    std::string FormatNumber(long long value)
    {
        constexpr char kThousandSep = ',';

        const bool isNegative = value < 0;
        const unsigned long long absVal = isNegative
            ? (0ULL - static_cast<unsigned long long>(value))
            : static_cast<unsigned long long>(value);

        const std::string digits = std::to_string(absVal);
        const std::size_t len = digits.size();

        std::string result;
        result.reserve(len + (len - 1) / 3 + (isNegative ? 1 : 0));

        if (isNegative)
        {
            result.push_back('-');
        }

        const std::size_t firstGroup = len % 3;
        for (std::size_t i = 0; i < len; ++i)
        {
            if (i > 0 && ((i - firstGroup) % 3 == 0))
            {
                result.push_back(kThousandSep);
            }
            result.push_back(digits[i]);
        }

        return result;
    }

    std::string ZeroPad(int value, int width)
    {
        const bool isNegative = value < 0;
        const unsigned int absVal = isNegative
            ? (0u - static_cast<unsigned int>(value))
            : static_cast<unsigned int>(value);

        std::string digits = std::to_string(absVal);
        const int targetDigits = isNegative ? (width - 1) : width;

        if (targetDigits > static_cast<int>(digits.size()))
        {
            digits.insert(0, static_cast<std::size_t>(targetDigits - static_cast<int>(digits.size())), '0');
        }

        return isNegative ? ("-" + digits) : digits;
    }

    int Utf8Length(const std::string& s)
    {
        int count = 0;
        std::size_t i = 0;
        while (i < s.size())
        {
            char32_t cp = 0;
            if (!DecodeUtf8(s, i, cp))
            {
                ++i;
            }
            ++count;
        }
        return count;
    }

    std::string PadRightUtf8(const std::string& s, int totalWidth)
    {
        const int currentLen = Utf8Length(s);
        if (currentLen >= totalWidth)
        {
            return s;
        }

        std::string result = s;
        result.append(static_cast<std::size_t>(totalWidth - currentLen), ' ');
        return result;
    }

    void StripUtf8Bom(std::string& s)
    {
        if (s.size() >= 3 &&
            static_cast<unsigned char>(s[0]) == 0xEFu &&
            static_cast<unsigned char>(s[1]) == 0xBBu &&
            static_cast<unsigned char>(s[2]) == 0xBFu)
        {
            s.erase(0, 3);
        }
    }

    void StripTrailingCR(std::string& s)
    {
        while (!s.empty() && s.back() == '\r')
        {
            s.pop_back();
        }
    }

    bool TryParseInt(const std::string& s, int& out)
    {
        return TryParseInteger<int>(s, out);
    }

    bool TryParseLongLong(const std::string& s, long long& out)
    {
        return TryParseInteger<long long>(s, out);
    }
}