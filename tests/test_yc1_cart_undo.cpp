// Phụ trách: TV4

#include "TestFramework.h"
#include "TestSuites.h"

#include "domain/Library.h"
#include "domain/books/Textbook.h"
#include "domain/borrowing/BorrowingSlip.h"
#include "domain/people/Student.h"
#include "domain/time/DateTime.h"
#include "fakes/FakeClock.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

// YC1 - Hoàn tác giỏ đặt trước (checklist 7.2 trong TV4-LocNMP.md): hoàn tác thêm, hoàn tác bỏ (chèn đúng
// vị trí cũ), từ chối khi sách đã bị độc giả khác đặt hoặc hết hạn mức, lịch sử rỗng, nhiều bước,
// lịch sử bị xóa sau ReaderReset và sau SendToLibrary. Quyết định thiết kế đã chọn: hoàn tác Remove bị từ chối thì GIỮ bước đó.

namespace {
    const std::string VALID_PHONE = "0912345678";
    const std::string REJECT_PREFIX = "[TỪ CHỐI HOÀN TÁC] ";

    // Kệ sách dựng sẵn: n cuốn Textbook khác tên, đều Available. unique_ptr giữ địa chỉ ổn định cho Book*.
    std::vector<std::unique_ptr<Textbook>> MakeShelf(int n) {
        const DateOnly publishDate(2020, 1, 1);
        const DateOnly today(2026, 1, 1);
        std::vector<std::unique_ptr<Textbook>> shelf;
        for (int i = 1; i <= n; ++i) {
            const std::string id = std::to_string(i);
            shelf.push_back(std::make_unique<Textbook>(id, "Giao trinh " + id, "Tac gia " + id,
                                                       publishDate, today, "Ke A",
                                                       BookStatus::Available, "CNTT"));
        }
        return shelf;
    }

    Student MakeStudent(const std::string& id) {
        return Student(id, "Doc gia " + id, VALID_PHONE, 0, "CNTT");
    }

    bool StartsWith(const std::string& text, const std::string& prefix) {
        return text.compare(0, prefix.size(), prefix) == 0;
    }

    void TestUndoAdd() {
        auto shelf = MakeShelf(2);
        Book* a = shelf[0].get();
        Book* b = shelf[1].get();
        Student st = MakeStudent("1");
        BorrowingSlip slip(&st);

        CHECK(slip.AddBook(a).success);
        CHECK(slip.AddBook(b).success);
        CHECK(b->GetStatus() == BookStatus::Reserved);
        CHECK(st.GetCurrBorrowAmount() == 2);

        const OperationResult r = slip.UndoLastCartAction();
        CHECK(r.success);
        CHECK(r.message == "[HOÀN TÁC] Đã bỏ cuốn [" + b->GetID() + "] vừa thêm khỏi giỏ.");
        CHECK(slip.GetBorrowBooks().size() == 1u);
        CHECK(slip.GetBorrowBooks()[0] == a);
        CHECK(b->GetStatus() == BookStatus::Available);
        CHECK(a->GetStatus() == BookStatus::Reserved);
        CHECK(st.GetCurrBorrowAmount() == 1);
    }

    void TestUndoRemoveRestoresPosition() {
        auto shelf = MakeShelf(3);
        Book* a = shelf[0].get();
        Book* b = shelf[1].get();
        Book* c = shelf[2].get();
        Student st = MakeStudent("2");
        BorrowingSlip slip(&st);

        slip += a;
        slip += b;
        slip += c;
        CHECK(slip.RemoveBook(2).success);               // bỏ B ở giữa
        CHECK(b->GetStatus() == BookStatus::Available);
        CHECK(st.GetCurrBorrowAmount() == 2);

        const OperationResult r = slip.UndoLastCartAction();
        CHECK(r.success);
        CHECK(r.message == "[HOÀN TÁC] Đã khôi phục cuốn [" + b->GetID() + "] vào vị trí số 2.");
        const std::vector<Book*>& cart = slip.GetBorrowBooks();
        CHECK(cart.size() == 3u);
        CHECK(cart[0] == a && cart[1] == b && cart[2] == c);   // B về đúng vị trí giữa
        CHECK(b->GetStatus() == BookStatus::Reserved);
        CHECK(st.GetCurrBorrowAmount() == 3);
    }

    void TestUndoRejectedWhenBookTakenByOtherReader() {
        auto shelf = MakeShelf(2);
        Book* a = shelf[0].get();
        Book* b = shelf[1].get();
        Student st = MakeStudent("3");
        Student other = MakeStudent("4");
        BorrowingSlip slip(&st);
        BorrowingSlip otherSlip(&other);

        slip += a;
        slip += b;
        slip -= 2;                                       // A bỏ B
        CHECK(otherSlip.AddBook(b).success);             // độc giả khác lập tức đặt B

        const OperationResult r = slip.UndoLastCartAction();
        CHECK(!r.success);
        CHECK(StartsWith(r.message, REJECT_PREFIX));
        // Giỏ không đổi, không vượt hạn mức, B vẫn thuộc người kia.
        CHECK(slip.GetBorrowBooks().size() == 1u);
        CHECK(slip.GetBorrowBooks()[0] == a);
        CHECK(st.GetCurrBorrowAmount() == 1);
        CHECK(b->GetStatus() == BookStatus::Reserved);
        CHECK(otherSlip.GetBorrowBooks().size() == 1u);
        CHECK(otherSlip.GetBorrowBooks()[0] == b);
        CHECK(other.GetCurrBorrowAmount() == 1);

        // Quyết định "giữ lại": bước bị từ chối vẫn nằm trong lịch sử.
        CHECK(slip.CanUndoCartAction());
        // Người kia trả B lại kệ -> hoàn tác của A giờ thành công, B về vị trí cũ.
        CHECK(otherSlip.UndoLastCartAction().success);
        CHECK(slip.UndoLastCartAction().success);
        CHECK(slip.GetBorrowBooks().size() == 2u);
        CHECK(slip.GetBorrowBooks()[1] == b);
        CHECK(st.GetCurrBorrowAmount() == 2);
    }

    void TestUndoRejectedWhenBorrowLimitReached() {
        auto shelf = MakeShelf(6);
        Student st = MakeStudent("5");                   // Sinh viên: tối đa 5 cuốn
        BorrowingSlip slip(&st);
        BorrowingSlip secondSlip(&st);                   // phiếu thứ hai của CÙNG độc giả

        for (std::size_t i = 0; i < 5; ++i) {
            CHECK(slip.AddBook(shelf[i].get()).success);
        }
        CHECK(st.GetCurrBorrowAmount() == 5);
        CHECK(!slip.AddBook(shelf[5].get()).success);    // vượt hạn mức

        slip -= 1;                                       // bỏ 1 cuốn -> còn 4
        // Lấp đầy lại bằng phiếu khác: nếu thêm trong cùng phiếu thì [U] sẽ hoàn tác bước thêm đó trước.
        CHECK(secondSlip.AddBook(shelf[5].get()).success);
        CHECK(st.GetCurrBorrowAmount() == 5);

        const OperationResult r = slip.UndoLastCartAction();
        CHECK(!r.success);
        CHECK(StartsWith(r.message, REJECT_PREFIX));
        CHECK(slip.GetBorrowBooks().size() == 4u);
        CHECK(st.GetCurrBorrowAmount() == 5);            // không vượt hạn mức
        CHECK(shelf[0]->GetStatus() == BookStatus::Available);
    }

    void TestUndoWithEmptyHistory() {
        auto shelf = MakeShelf(1);
        Student st = MakeStudent("6");
        BorrowingSlip slip(&st);

        CHECK(!slip.CanUndoCartAction());
        const OperationResult r = slip.UndoLastCartAction();
        CHECK(!r.success);
        CHECK(r.message == "[THÔNG BÁO] Không còn thao tác nào để hoàn tác!");
        CHECK(slip.GetBorrowBooks().empty());
        CHECK(st.GetCurrBorrowAmount() == 0);

        // Thao tác bị từ chối không được ghi vào lịch sử.
        CHECK(!slip.RemoveBook(1).success);
        CHECK(!slip.AddBook(nullptr).success);
        CHECK(!slip.CanUndoCartAction());
        CHECK(shelf[0]->GetStatus() == BookStatus::Available);
    }

    void TestUndoManyStepsBackToStart() {
        auto shelf = MakeShelf(3);
        Book* a = shelf[0].get();
        Book* b = shelf[1].get();
        Book* c = shelf[2].get();
        Student st = MakeStudent("7");
        BorrowingSlip slip(&st);

        slip += a;          // [A]
        slip += b;          // [A, B]
        slip -= 1;          // [B]
        slip += c;          // [B, C]
        slip -= 1;          // [C]
        CHECK(slip.GetBorrowBooks().size() == 1u);
        CHECK(slip.GetBorrowBooks()[0] == c);
        CHECK(!slip.AddBook(c).success);                 // trùng sách -> từ chối, không ghi lịch sử

        // Hoàn tác từng bước, kiểm tra giỏ sau mỗi bước.
        CHECK(slip.UndoLastCartAction().success);        // [B, C]
        CHECK(slip.GetBorrowBooks().size() == 2u && slip.GetBorrowBooks()[0] == b);
        CHECK(slip.UndoLastCartAction().success);        // [B]
        CHECK(slip.GetBorrowBooks().size() == 1u && slip.GetBorrowBooks()[0] == b);
        CHECK(slip.UndoLastCartAction().success);        // [A, B]
        CHECK(slip.GetBorrowBooks().size() == 2u && slip.GetBorrowBooks()[0] == a);
        CHECK(slip.UndoLastCartAction().success);        // [A]
        CHECK(slip.UndoLastCartAction().success);        // []
        CHECK(!slip.CanUndoCartAction());

        CHECK(slip.GetBorrowBooks().empty());
        CHECK(st.GetCurrBorrowAmount() == 0);
        CHECK(a->GetStatus() == BookStatus::Available);
        CHECK(b->GetStatus() == BookStatus::Available);
        CHECK(c->GetStatus() == BookStatus::Available);
    }

    void TestReaderResetClearsHistory() {
        auto shelf = MakeShelf(2);
        Student st = MakeStudent("8");
        BorrowingSlip slip(&st);

        slip += shelf[0].get();
        slip += shelf[1].get();
        slip -= 1;
        CHECK(slip.CanUndoCartAction());

        slip.ReaderReset();
        CHECK(!slip.CanUndoCartAction());
        CHECK(!slip.UndoLastCartAction().success);
        CHECK(slip.GetBorrowBooks().empty());
        CHECK(st.GetCurrBorrowAmount() == 0);
        CHECK(shelf[0]->GetStatus() == BookStatus::Available);
        CHECK(shelf[1]->GetStatus() == BookStatus::Available);
    }

    void TestSendToLibraryBlocksUndo() {
        // Sách và độc giả khai báo TRƯỚC lib: lib bị hủy trước, nên phiếu nằm trong lib
        // không bao giờ giữ Book*/Reader* trỏ vào đối tượng đã chết (R13).
        auto shelf = MakeShelf(2);
        Book* a = shelf[0].get();
        Book* b = shelf[1].get();
        Student st = MakeStudent("9");
        FakeClock clock(DateOnly(2026, 1, 1), TimeOnly(9, 0));   // clock trước lib: lib giữ const IClock&
        Library lib("Thu vien YC1", clock);

        // SendToLibrary gọi shared_from_this() -> phiếu bắt buộc nằm trong shared_ptr.
        auto slip = std::make_shared<BorrowingSlip>(&st);
        *slip += a;
        *slip += b;
        *slip -= 2;                                      // giỏ [A], lịch sử còn 3 bước
        CHECK(slip->CanUndoCartAction());                // trước khi gửi: VẪN hoàn tác được

        CHECK(slip->SendToLibrary(lib, SlipStatus::WaitingForPickup).success);

        CHECK(!slip->CanUndoCartAction());
        const OperationResult r = slip->UndoLastCartAction();
        CHECK(!r.success);
        // Khớp đúng câu [LỖI] (không phải "Không còn thao tác..."): chứng minh kiểm tra trạng thái đi trước.
        CHECK(r.message == "[LỖI] Phiếu đã gửi lên thư viện, không thể hoàn tác thao tác giỏ!");

        // Giỏ, sách và hạn mức không đổi.
        CHECK(slip->GetBorrowBooks().size() == 1u);
        CHECK(slip->GetBorrowBooks()[0] == a);
        CHECK(a->GetStatus() == BookStatus::Reserved);
        CHECK(b->GetStatus() == BookStatus::Available);
        CHECK(st.GetCurrBorrowAmount() == 1);

        // Phiếu đã rời trạng thái Draft nên cũng không thêm sách được nữa.
        CHECK(!slip->AddBook(b).success);
        CHECK(!slip->CanUndoCartAction());
    }
}

void TestCartUndoYC1() {
    TestUndoAdd();
    TestUndoRemoveRestoresPosition();
    TestUndoRejectedWhenBookTakenByOtherReader();
    TestUndoRejectedWhenBorrowLimitReached();
    TestUndoWithEmptyHistory();
    TestUndoManyStepsBackToStart();
    TestReaderResetClearsHistory();
    TestSendToLibraryBlocksUndo();
}
