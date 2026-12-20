// Phụ trách: TV2

#include "TestFramework.h"
#include "TestSuites.h"

// TODO(TV2): AddBook(std::move) chuyển quyền sở hữu, RemoveBook bị chặn khi sách còn trong phiếu, RemoveReader dọn phiếu trước khi hủy, AdjustBookStatusWhenInterupted.

void TestOwnershipAndSafetyConstraintsMC2()
{
}
// Phụ trách: TV2

#include "TestFramework.h"
#include "TestSuites.h"

#include "domain/Library.h"
#include "domain/books/Textbook.h"
#include "domain/people/Librarian.h"
#include "domain/people/Student.h"
#include "domain/time/Shift.h"
#include "fakes/FakeClock.h"

#include <memory>
#include <stdexcept>

namespace
{
    std::unique_ptr<Textbook> MakeBook(const std::string& id, const std::string& name, const DateOnly& today,
                                       BookStatus status = BookStatus::Available)
    {
        return std::make_unique<Textbook>(id, name, "Tác giả", DateOnly(2020, 1, 1), today, "A01", status, "C++");
    }

    void TestMoveOwnershipIntoLibrary()
    {
        FakeClock clock(DateOnly(2026, 4, 1), TimeOnly(10, 0));
        Library lib("Thư viện MC2", clock);

        auto book = MakeBook("TB0001", "C++ Core", clock.Today());
        Book* raw = book.get();
        CHECK(lib.AddBook(std::move(book)).success);
        CHECK(book == nullptr);                       // quyền sở hữu đã chuyển hẳn sang Library
        CHECK(lib.FindBook("tb0001") == raw);         // tra cứu không phân biệt hoa/thường
        CHECK(lib.GetBookStorage().size() == 1u);

        // Trùng mã -> từ chối, kho không đổi.
        CHECK(!lib.AddBook(MakeBook("TB0001", "Khác", clock.Today())).success);
        CHECK(lib.GetBookStorage().size() == 1u);

        // nullptr -> ném (lỗi lập trình, không phải nghiệp vụ).
        CHECK_THROWS(std::invalid_argument, lib.AddBook(nullptr));
        CHECK_THROWS(std::invalid_argument, Library("   ", clock));
    }

    void TestDeletionGuardsAndRecovery()
    {
        FakeClock clock(DateOnly(2026, 4, 1), TimeOnly(10, 0));
        Library lib("Thư viện MC2", clock);

        lib.AddBook(MakeBook("TB0001", "C++ Core", clock.Today()));
        lib.AddBook(MakeBook("TB0002", "Orphan Book", clock.Today(), BookStatus::Reserved));
        lib.AddReader(std::make_unique<Student>("ST0001", "An", "0901111111", 0, "CNTT"));
        lib.AddLibrarian(std::make_unique<Librarian>("LB01", "Admin", "0909999999", Shift(TimeOnly(0, 0), TimeOnly(23, 59))));

        // Sách Reserved "mồ côi" (không thuộc phiếu chờ nào) được phục hồi về Available.
        CHECK(lib.AdjustBookStatusWhenInterupted() == 1);
        CHECK(lib.FindBook("TB0002")->GetStatus() == BookStatus::Available);

        auto slip = std::make_shared<BorrowingSlip>(lib.FindReader("ST0001"));
        CHECK(slip->AddBook(lib.FindBook("TB0001")).success);
        CHECK(slip->SendToLibrary(lib, SlipStatus::WaitingForPickup).success);

        // Sách thuộc phiếu đang chờ thì KHÔNG bị phục hồi nhầm.
        CHECK(lib.AdjustBookStatusWhenInterupted() == 0);
        CHECK(lib.FindBook("TB0001")->GetStatus() == BookStatus::Reserved);

        CHECK(lib.HandoverSlip(slip->GetID(), lib.FindLibrarian("LB01")).success);
        CHECK(!lib.RemoveBook("TB0001").success);     // đang mượn
        CHECK(!lib.RemoveReader("ST0001").success);   // đang giữ sách

        CHECK(lib.ReturnSlip(slip->GetID(), 0, 0).success);
        lib.FindBook("TB0001")->ChangeStatus(BookStatus::Available);

        // Sách còn trong lịch sử phiếu -> chặn xóa (chống Book* treo).
        CHECK(!lib.RemoveBook("TB0001").success);
        CHECK(lib.FindBook("TB0001") != nullptr);

        // Độc giả hết nợ, hết sách -> xóa được, phiếu của họ bị dọn TRƯỚC.
        CHECK(lib.RemoveReader("ST0001").success);
        CHECK(lib.FindReader("ST0001") == nullptr);
        CHECK(lib.GetList_of_BorrowingSlip().empty());

        // Không còn phiếu nào tham chiếu -> xóa sách được, map và vector thứ tự đồng bộ.
        CHECK(lib.RemoveBook("TB0001").success);
        CHECK(lib.FindBook("TB0001") == nullptr);
        CHECK(lib.GetBookStorage().size() == 1u);
    }

    void TestRemoveReaderWithDebtRejected()
    {
        FakeClock clock(DateOnly(2026, 4, 1), TimeOnly(10, 0));
        Library lib("Thư viện MC2", clock);
        lib.AddReader(std::make_unique<Student>("ST0002", "Bình", "0901111112", 5000, "CNTT"));
        CHECK(!lib.RemoveReader("ST0002").success);
        CHECK(lib.FindReader("ST0002") != nullptr);
        CHECK(!lib.RemoveReader("ST9999").success);
    }
}

void TestOwnershipAndSafetyConstraintsMC2()
{
    TestMoveOwnershipIntoLibrary();
    TestDeletionGuardsAndRecovery();
    TestRemoveReaderWithDebtRejected();
}
