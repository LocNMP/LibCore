#ifndef DOMAIN_COMMON_ITOCSV_H
#define DOMAIN_COMMON_ITOCSV_H

// Phụ trách: TV3

#include <string>

class IToCSV
{
public:
    virtual std::string ToCSV() const = 0;
    virtual ~IToCSV() = default;
};

#endif
