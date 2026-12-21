// Phụ trách: TV4 (YC1 - Hoàn tác giỏ đặt trước)

#include "domain/borrowing/BorrowingSlip.h"

#include "domain/books/Book.h"
#include "domain/people/Reader.h"

#include <cstddef>
#include <stdexcept>
#include <string>

// Quyết định thiết kế YC1 (ghi vào D3): khi hoàn tác một bước Remove bị từ chối, bước đó được GIỮ LẠI
// trong undoStack. Nhờ vậy giỏ luôn trở lại đúng trạng thái cũ theo thứ tự ngược, và position đã lưu
// của mọi bước luôn còn đúng. Đánh đổi: [U] có thể dừng ở bước đó cho tới khi sách trống lại,
// độc giả làm mới giỏ (ReaderReset) hoặc gửi phiếu (SendToLibrary).

void BorrowingSlip::ClearUndoHistory() {
    this->undoStack.clear();
}

OperationResult BorrowingSlip::AddBook(Book* book) {
    // Luật chung của TV1: Draft, khác null, không trùng SameAs, CanBorrowBy (sẵn sàng, còn hạn mức...).
    const OperationResult check = this->ValidateCanAddBook(book);
    if (!check.success) {
        return check;
    }

    const int position = static_cast<int>(this->lBorrowBooks.size());

    // Gọi hàm có thể ném trước, rồi mới sửa giỏ: nếu ném thì giỏ chưa bị đụng tới.
    this->rBorrower->IncreaseBorrowAmount(1);
    this->lBorrowBooks.push_back(book);
    book->ChangeStatus(BookStatus::Reserved);
    this->undoStack.push_back(CartAction{ CartActionType::Add, book, position });
    return OperationResult::Ok();
}

OperationResult BorrowingSlip::RemoveBook(int oneBasedIndex) {
    if (this->eStatus != SlipStatus::Draft) {
        return OperationResult::Fail("[LỖI] Chỉ có thể xóa sách khi phiếu đang ở trạng thái Draft!");
    }
    if (oneBasedIndex < 1 || oneBasedIndex > static_cast<int>(this->lBorrowBooks.size())) {
        return OperationResult::Fail("[LỖI] Số thứ tự không hợp lệ! Hủy tác vụ!");
    }

    const int position = oneBasedIndex - 1;
    Book* book = this->lBorrowBooks[static_cast<std::size_t>(position)];

    this->rBorrower->DecreaseBorrowAmount(1);
    this->lBorrowBooks.erase(this->lBorrowBooks.begin() + position);
    book->ChangeStatus(BookStatus::Available);
    this->undoStack.push_back(CartAction{ CartActionType::Remove, book, position });
    return OperationResult::Ok();
}

void BorrowingSlip::ReaderReset() {
    if (this->eStatus != SlipStatus::Draft) {
        throw std::logic_error("Chỉ có thể làm mới giỏ sách khi phiếu đang ở trạng thái Draft!");
    }

    if (!this->lBorrowBooks.empty()) {
        // DecreaseBorrowAmount(0) sẽ ném, nên chỉ gọi khi giỏ có sách.
        this->rBorrower->DecreaseBorrowAmount(static_cast<int>(this->lBorrowBooks.size()));
    }
    for (Book* book : this->lBorrowBooks) {
        book->ChangeStatus(BookStatus::Available);
    }
    this->lBorrowBooks.clear();

    // Giỏ vừa đổi mà không ghi vào undoStack, nên lịch sử cũ không còn đúng: xóa sạch.
    this->ClearUndoHistory();
}

bool BorrowingSlip::CanUndoCartAction() const {
    return this->eStatus == SlipStatus::Draft && !this->undoStack.empty();
}

OperationResult BorrowingSlip::UndoLastCartAction() {
    if (this->eStatus != SlipStatus::Draft) {
        return OperationResult::Fail("[LỖI] Phiếu đã gửi lên thư viện, không thể hoàn tác thao tác giỏ!");
    }
    if (this->undoStack.empty()) {
        return OperationResult::Fail("[THÔNG BÁO] Không còn thao tác nào để hoàn tác!");
    }

    const CartAction action = this->undoStack.back();

    if (action.type == CartActionType::Add) {
        // Nhờ thứ tự vào sau ra trước, giỏ đang y hệt lúc vừa thêm: sách nằm đúng ở action.position.
        if (action.position < 0 ||
            action.position >= static_cast<int>(this->lBorrowBooks.size()) ||
            this->lBorrowBooks[static_cast<std::size_t>(action.position)] != action.book) {
            throw std::logic_error("Lịch sử hoàn tác không khớp với giỏ sách hiện tại!");
        }

        this->rBorrower->DecreaseBorrowAmount(1);
        this->lBorrowBooks.erase(this->lBorrowBooks.begin() + action.position);
        action.book->ChangeStatus(BookStatus::Available);
        this->undoStack.pop_back();
        return OperationResult::Ok("[HOÀN TÁC] Đã bỏ cuốn [" + action.book->GetID() + "] vừa thêm khỏi giỏ.");
    }

    // Hoàn tác Remove: kiểm tra lại, vì trong lúc đó sách có thể đã bị người khác đặt,
    // độc giả bị ghi nợ, hoặc đã chạm hạn mức.
    const OperationResult check = this->ValidateCanAddBook(action.book);
    if (!check.success) {
        // GIỮ bước này trong undoStack (quyết định thiết kế ở đầu file), giỏ không đổi.
        return OperationResult::Fail("[TỪ CHỐI HOÀN TÁC] " + check.message);
    }

    int position = action.position;
    if (position < 0 || position > static_cast<int>(this->lBorrowBooks.size())) {
        position = static_cast<int>(this->lBorrowBooks.size());   // phòng thủ: chèn cuối
    }

    this->rBorrower->IncreaseBorrowAmount(1);
    this->lBorrowBooks.insert(this->lBorrowBooks.begin() + position, action.book);
    action.book->ChangeStatus(BookStatus::Reserved);
    this->undoStack.pop_back();
    return OperationResult::Ok("[HOÀN TÁC] Đã khôi phục cuốn [" + action.book->GetID() +
                               "] vào vị trí số " + std::to_string(position + 1) + ".");
}

BorrowingSlip& BorrowingSlip::operator+=(Book* book) {
    (void)this->AddBook(book);
    return *this;
}

BorrowingSlip& BorrowingSlip::operator-=(int oneBasedIndex) {
    (void)this->RemoveBook(oneBasedIndex);
    return *this;
}
