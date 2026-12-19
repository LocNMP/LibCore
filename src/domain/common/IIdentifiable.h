#ifndef DOMAIN_COMMON_IIDENTIFIABLE_H
#define DOMAIN_COMMON_IIDENTIFIABLE_H

// Phụ trách: TV3

#include <string>

class IIdentifiable
{
public:
    virtual std::string GetID() const = 0;
    virtual ~IIdentifiable() = default;
};

#endif
