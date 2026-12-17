#ifndef DOMAIN_COMMON_OPERATION_RESULT_H
#define DOMAIN_COMMON_OPERATION_RESULT_H

// Phụ trách: TV1
// Hợp đồng dùng chung cho cả nhóm: Domain trả về OperationResult thay cho std::cout.

#include <string>

// Value object representing the outcome of a domain operation without performing I/O.
struct OperationResult
{
    bool success;
    std::string message;

    static OperationResult Ok(const std::string& msg = "")
    {
        return OperationResult{ true, msg };
    }

    static OperationResult Fail(const std::string& msg)
    {
        return OperationResult{ false, msg };
    }

    bool operator==(const OperationResult& other) const
    {
        return success == other.success && message == other.message;
    }

    bool operator!=(const OperationResult& other) const
    {
        return !(*this == other);
    }
};

#endif
