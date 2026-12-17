// Bộ chạy test chung. Mỗi thành viên chỉ viết test trong file test_*.cpp của mình,
// KHÔNG cần sửa file này (trừ khi nhóm thống nhất thêm bộ test mới).

#include "TestFramework.h"

#include <exception>
#include <iostream>

void RunTimeTests();          // TV4 - test_time.cpp
void RunBookTests();          // TV2 - test_books.cpp
void RunReaderTests();        // TV3 - test_readers.cpp
void RunStorageTests();       // TV5 - test_storage.cpp
void RunLibraryCoreTests();   // TV1 - test_library_core.cpp
void RunLibraryAdminTests();  // TV6 - test_library_admin.cpp

namespace
{
    void RunSuite(const char* name, void (*suite)())
    {
        std::cout << "[SUITE] " << name << std::endl;
        try
        {
            suite();
        }
        catch (const std::exception& ex)
        {
            ++TestFramework::FailedCount();
            std::cerr << "  [FAIL] Ngoại lệ không mong đợi: " << ex.what() << std::endl;
        }
    }
}

int main()
{
    RunSuite("Value Objects & IClock (TV4)", RunTimeTests);
    RunSuite("Books & MC3 polymorphism (TV2)", RunBookTests);
    RunSuite("Readers & debt boundaries (TV3)", RunReaderTests);
    RunSuite("FakeStorage persistence roundtrip (TV5)", RunStorageTests);
    RunSuite("Library core: ownership & borrowing (TV1)", RunLibraryCoreTests);
    RunSuite("Library admin & statistics (TV6)", RunLibraryAdminTests);

    std::cout << "\n" << TestFramework::CheckCount() << " checks, "
              << TestFramework::FailedCount() << " failed." << std::endl;
    return TestFramework::FailedCount() == 0 ? 0 : 1;
}
