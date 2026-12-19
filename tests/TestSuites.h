#ifndef TESTS_TEST_SUITES_H
#define TESTS_TEST_SUITES_H

// Phụ trách: TV2 (Maintainer test)
// Khai báo 8 suite bắt buộc theo đề (Mục 5.3). Mỗi hàm được cài đặt trong file test của người phụ trách.

// 1. TestEntityInvariantsMC1 - gồm 3 phần, mỗi người một file để tránh xung đột:
void TestEntityInvariantsMC1_Slip();     // TV1 - test_mc1_slip_invariants.cpp   (phiếu & chốt chặn kho/thu phạt)
void TestEntityInvariantsMC1_Book();     // TV3 - test_mc1_book_invariants.cpp   (năm >= 1800, tương lai, cấm ';')
void TestEntityInvariantsMC1_Reader();   // TV4 - test_mc1_reader_invariants.cpp (biên công nợ & hạn mức SV/GV)

// 2-3. MC2 - TV2
void TestOwnershipAndSafetyConstraintsMC2();   // test_mc2_ownership.cpp
void TestFakeStoragePersistenceRoundtrip();    // test_mc2_storage_roundtrip.cpp

// 4. MC3 - TV3
void TestPolymorphismAndFakeClockOverdueMC3(); // test_mc3_polymorphism.cpp

// 5. Value Objects - TV5
void TestValueObjectsAndBoundaries();          // test_value_objects.cpp

// 6. YC1 - TV4
void TestCartUndoYC1();                        // test_yc1_cart_undo.cpp

// 7. YC2 - TV5
void TestMultiFormatReportExportYC2();         // test_yc2_report.cpp

// 8. YC3 - TV6
void TestEventNotificationYC3();               // test_yc3_notification.cpp

#endif
