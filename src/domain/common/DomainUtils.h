#ifndef DOMAIN_COMMON_DOMAIN_UTILS_H
#define DOMAIN_COMMON_DOMAIN_UTILS_H

// Phụ trách: TV5

#include <string>
#include <vector>

// Pure portable C++17 string & formatting helpers for Domain Core.
// Zero OS-specific headers (no <windows.h>), zero file I/O, zero console I/O.
namespace DomainUtils
{
    std::string Trim(const std::string& s);
    bool IsNullOrWhiteSpace(const std::string& s);
    std::string ToUpperUtf8(const std::string& s);
    std::string ToLowerUtf8(const std::string& s);
    bool StartsWith(const std::string& s, const std::string& prefix);
    bool Contains(const std::string& s, char ch);
    bool Contains(const std::string& s, const std::string& sub);
    bool AllDigits(const std::string& s);
    std::vector<std::string> Split(const std::string& s, char delim);
    std::string RemoveQuote(const std::string& text);
    std::string FormatNumber(long long value);
    std::string ZeroPad(int value, int width);
    int Utf8Length(const std::string& s);
    std::string PadRightUtf8(const std::string& s, int totalWidth);
    void StripUtf8Bom(std::string& s);
    void StripTrailingCR(std::string& s);
    bool TryParseInt(const std::string& s, int& out);
    bool TryParseLongLong(const std::string& s, long long& out);
}

#endif
