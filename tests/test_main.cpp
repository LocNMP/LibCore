// Phụ trách: TV2 (Maintainer test)
// Bộ chạy 8 suite bắt buộc. Mỗi thành viên chỉ viết test trong file test_*.cpp của mình,
// KHÔNG cần sửa file này (trừ khi nhóm thống nhất thêm suite mới).

#include "TestFramework.h"
#include "TestSuites.h"

#include <exception>
#include <iostream>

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

    void TestEntityInvariantsMC1()
    {
        TestEntityInvariantsMC1_Slip();
        TestEntityInvariantsMC1_Book();
        TestEntityInvariantsMC1_Reader();
    }
}

int main()
{
    RunSuite("1/8 TestEntityInvariantsMC1 (TV1, TV3, TV4)", TestEntityInvariantsMC1);
    RunSuite("2/8 TestOwnershipAndSafetyConstraintsMC2 (TV2)", TestOwnershipAndSafetyConstraintsMC2);
    RunSuite("3/8 TestFakeStoragePersistenceRoundtrip (TV2)", TestFakeStoragePersistenceRoundtrip);
    RunSuite("4/8 TestPolymorphismAndFakeClockOverdueMC3 (TV3)", TestPolymorphismAndFakeClockOverdueMC3);
    RunSuite("5/8 TestValueObjectsAndBoundaries (TV5)", TestValueObjectsAndBoundaries);
    RunSuite("6/8 TestCartUndoYC1 (TV4)", TestCartUndoYC1);
    RunSuite("7/8 TestMultiFormatReportExportYC2 (TV5)", TestMultiFormatReportExportYC2);
    RunSuite("8/8 TestEventNotificationYC3 (TV6)", TestEventNotificationYC3);

    std::cout << "\n" << TestFramework::CheckCount() << " checks, "
              << TestFramework::FailedCount() << " failed." << std::endl;
    return TestFramework::FailedCount() == 0 ? 0 : 1;
}
