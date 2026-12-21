// Phụ trách: TV4

#include "TestFramework.h"
#include "TestSuites.h"

#include "domain/people/Lecturer.h"
#include "domain/people/Reader.h"
#include "domain/people/Student.h"

#include <stdexcept>
#include <string>

// Invariant Độc giả (checklist 7.1 trong TV4-LocNMP.md): mã định danh, tên, SĐT đúng 10 chữ số,
// nợ >= 0, nộp âm/vượt nợ, hạn mức SV 5 cuốn / GV 15 cuốn, chính sách luận văn, ToCSV, đa hình qua Reader*.

namespace {
    const std::string VALID_PHONE = "0912345678";

    Student MakeStudent(long long debt = 0) {
        return Student("1", "Nguyen Van A", VALID_PHONE, debt, "CNTT");
    }

    Lecturer MakeLecturer(long long debt = 0) {
        return Lecturer("1", "Tran Thi B", VALID_PHONE, debt, "Khoa CNTT");
    }

    void TestIdNormalization() {
        // Chỉ nhập số -> tự thêm tiền tố.
        CHECK(Student("7", "A", VALID_PHONE, 0, "CNTT").GetID() == "ST7");
        CHECK(Lecturer("5", "B", VALID_PHONE, 0, "CNTT").GetID() == "LT5");
        // Có khoảng trắng, chữ thường -> cắt và viết hoa.
        CHECK(Student(" st12 ", "A", VALID_PHONE, 0, "CNTT").GetID() == "ST12");

        CHECK_THROWS(std::invalid_argument, Student("STA1", "A", VALID_PHONE, 0, "CNTT"));
        CHECK_THROWS(std::invalid_argument, Student("ST", "A", VALID_PHONE, 0, "CNTT"));
        CHECK_THROWS(std::invalid_argument, Student("", "A", VALID_PHONE, 0, "CNTT"));
        CHECK_THROWS(std::invalid_argument, Student("   ", "A", VALID_PHONE, 0, "CNTT"));
        CHECK_THROWS(std::invalid_argument, Student("ST1;", "A", VALID_PHONE, 0, "CNTT"));
        // Sai tiền tố: mã giảng viên đưa vào sinh viên.
        CHECK_THROWS(std::invalid_argument, Student("LT5", "A", VALID_PHONE, 0, "CNTT"));
    }

    void TestNameMajorFaculty() {
        CHECK_THROWS(std::invalid_argument, Student("1", "", VALID_PHONE, 0, "CNTT"));
        CHECK_THROWS(std::invalid_argument, Student("1", "   ", VALID_PHONE, 0, "CNTT"));
        CHECK_THROWS(std::invalid_argument, Student("1", "Nguyen;A", VALID_PHONE, 0, "CNTT"));

        CHECK_THROWS(std::invalid_argument, Student("1", "A", VALID_PHONE, 0, ""));
        CHECK_THROWS(std::invalid_argument, Student("1", "A", VALID_PHONE, 0, "CN;TT"));
        CHECK_THROWS(std::invalid_argument, Lecturer("1", "B", VALID_PHONE, 0, ""));
        CHECK_THROWS(std::invalid_argument, Lecturer("1", "B", VALID_PHONE, 0, "Khoa;CNTT"));

        // Tên được cắt khoảng trắng hai đầu.
        CHECK(Student("1", "  An  ", VALID_PHONE, 0, "CNTT").GetName() == "An");
    }

    void TestPhoneNumber() {
        CHECK_THROWS(std::invalid_argument, Student("1", "A", "091234567", 0, "CNTT"));    // 9 chữ số
        CHECK_THROWS(std::invalid_argument, Student("1", "A", "09123456789", 0, "CNTT"));  // 11 chữ số
        CHECK_THROWS(std::invalid_argument, Student("1", "A", "09123a5678", 0, "CNTT"));   // có chữ cái
        CHECK_THROWS(std::invalid_argument, Student("1", "A", "", 0, "CNTT"));
        CHECK_THROWS(std::invalid_argument, Student("1", "A", "091234;678", 0, "CNTT"));
        CHECK(MakeStudent().GetPhoneNumber() == VALID_PHONE);

        // UpdatePhoneNumber sai -> ném VÀ SĐT cũ giữ nguyên.
        Student st = MakeStudent();
        CHECK_THROWS(std::invalid_argument, st.UpdatePhoneNumber("123"));
        CHECK(st.GetPhoneNumber() == VALID_PHONE);
        st.UpdatePhoneNumber("0987654321");
        CHECK(st.GetPhoneNumber() == "0987654321");
    }

    void TestDebt() {
        CHECK_THROWS(std::invalid_argument, MakeStudent(-1));
        CHECK_THROWS(std::invalid_argument, MakeLecturer(-1));

        Student st = MakeStudent(10000);
        CHECK_THROWS(std::invalid_argument, st.PayDebt(-1));
        CHECK_THROWS(std::invalid_argument, st.PayDebt(10001));
        CHECK(st.GetTotalDebt() == 10000);   // nộp sai không làm đổi nợ
        st.PayDebt(10000);
        CHECK(st.GetTotalDebt() == 0);

        CHECK_THROWS(std::invalid_argument, st.AddDebt(-1));
        st.AddDebt(0);
        CHECK(st.GetTotalDebt() == 0);
        st.AddDebt(5000);
        CHECK(st.GetTotalDebt() == 5000);
    }

    void TestBorrowAmount() {
        Student st = MakeStudent();
        st.IncreaseBorrowAmount(5);
        CHECK(st.GetCurrBorrowAmount() == 5);
        CHECK_THROWS(std::invalid_argument, st.IncreaseBorrowAmount(1));
        CHECK(st.GetCurrBorrowAmount() == 5);   // ném thì không đổi

        Lecturer lt = MakeLecturer();
        lt.IncreaseBorrowAmount(15);
        CHECK(lt.GetCurrBorrowAmount() == 15);
        CHECK_THROWS(std::invalid_argument, lt.IncreaseBorrowAmount(1));

        Student other = MakeStudent();
        CHECK_THROWS(std::invalid_argument, other.IncreaseBorrowAmount(-1));
        CHECK_THROWS(std::invalid_argument, other.DecreaseBorrowAmount(0));
        CHECK_THROWS(std::invalid_argument, other.DecreaseBorrowAmount(1));   // đang 0, giảm xuống -1
        other.IncreaseBorrowAmount(2);
        other.DecreaseBorrowAmount(2);
        CHECK(other.GetCurrBorrowAmount() == 0);
    }

    void TestCanBorrow() {
        CHECK(MakeStudent().CanBorrow());
        CHECK(!MakeStudent(1).CanBorrow());   // còn nợ

        Student st = MakeStudent();
        st.IncreaseBorrowAmount(4);
        CHECK(st.CanBorrow());
        st.IncreaseBorrowAmount(1);
        CHECK(!st.CanBorrow());               // chạm hạn mức
    }

    void TestPolymorphismThroughReaderPointer() {
        Student st = MakeStudent();
        Lecturer lt = MakeLecturer();
        const Reader* stReader = &st;
        const Reader* ltReader = &lt;

        CHECK(stReader->GetMaxBorrowAmount() == 5);
        CHECK(stReader->GetMaxBorrowPeriod() == 14);
        CHECK(stReader->GetFineDiscountRate() == 0.0);
        CHECK(!stReader->IsEligibleForThesis("Kinh te"));

        CHECK(ltReader->GetMaxBorrowAmount() == 15);
        CHECK(ltReader->GetMaxBorrowPeriod() == 45);
        CHECK(ltReader->GetFineDiscountRate() == 0.5);
        CHECK(ltReader->IsEligibleForThesis("Kinh te"));

        // GetDetails gọi qua const Person& vẫn ra đủ dòng của lớp con.
        const Person& stPerson = st;
        const auto details = stPerson.GetDetails();
        CHECK(details.size() == 7u);
        CHECK(details.front().first == "Mã định danh");
        CHECK(details.back().first == "Chuyên ngành");
        CHECK(details.back().second == "CNTT");
    }

    void TestThesisPolicy() {
        Student st = MakeStudent();
        CHECK(st.IsEligibleForThesis("CNTT"));
        CHECK(st.IsEligibleForThesis("  cntt  "));   // khác hoa/thường, có khoảng trắng
        CHECK(!st.IsEligibleForThesis("Kinh te"));
        CHECK(MakeLecturer().IsEligibleForThesis("Bat ky nganh nao"));
    }

    void TestToCSV() {
        CHECK(Student("1", "Nguyen Van A", VALID_PHONE, 15000, "CNTT").ToCSV() ==
              "ST1;Nguyen Van A;0912345678;15000;CNTT");
        CHECK(Lecturer("2", "Tran Thi B", VALID_PHONE, 0, "Khoa CNTT").ToCSV() ==
              "LT2;Tran Thi B;0912345678;0;Khoa CNTT");
    }
}

void TestEntityInvariantsMC1_Reader() {
    TestIdNormalization();
    TestNameMajorFaculty();
    TestPhoneNumber();
    TestDebt();
    TestBorrowAmount();
    TestCanBorrow();
    TestPolymorphismThroughReaderPointer();
    TestThesisPolicy();
    TestToCSV();
}
