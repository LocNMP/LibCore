#ifndef TESTS_TEST_FRAMEWORK_H
#define TESTS_TEST_FRAMEWORK_H

// Phụ trách: TV2 (Maintainer test)

// Bộ khung kiểm thử tối giản dùng chung cho cả nhóm (không cần thư viện ngoài).
// Cách dùng trong file test của mình:
//     CHECK(reader.GetTotalDebt() == 0);
//     CHECK_THROWS(std::invalid_argument, Student("ST1", "A", "123", 0, "CNTT"));

#include <iostream>

namespace TestFramework
{
    inline int& FailedCount()
    {
        static int count = 0;
        return count;
    }

    inline int& CheckCount()
    {
        static int count = 0;
        return count;
    }

    inline void Check(bool condition, const char* expression, const char* file, int line)
    {
        ++CheckCount();
        if (!condition)
        {
            ++FailedCount();
            std::cerr << "  [FAIL] " << file << ":" << line << "  " << expression << std::endl;
        }
    }

    template <typename ExceptionType, typename Func>
    void ExpectThrows(Func fn, const char* expression, const char* file, int line)
    {
        bool threw = false;
        try
        {
            fn();
        }
        catch (const ExceptionType&)
        {
            threw = true;
        }
        catch (...)
        {
        }
        Check(threw, expression, file, line);
    }
}

#define CHECK(condition) \
    TestFramework::Check((condition), #condition, __FILE__, __LINE__)

#define CHECK_THROWS(ExceptionType, statement) \
    TestFramework::ExpectThrows<ExceptionType>([&]() { (void)(statement); }, #statement, __FILE__, __LINE__)

#endif
