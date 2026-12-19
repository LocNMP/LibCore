// Phụ trách: TV1 (MC1 - Đối tượng luôn hợp lệ)

#include "domain/borrowing/BorrowingSlip.h"

// TODO(TV1): cài đặt nhóm [TV1] trong BorrowingSlip.h:
//   - 2 constructor (phiếu mới ở Draft; constructor dựng lại từ lưu trữ phải kiểm tra đủ invariant).
//   - Getter có chốt trạng thái: GetBorrowDate/GetDueDate/GetReturnDate ném std::logic_error khi optional rỗng.
//   - SetID, SetIDPrivate, SetApprover, GetStatusMessage, ToCSV.
//   - ValidateCanAddBook: luật chung để đưa 1 sách vào giỏ (TV4 dùng lại trong AddBook và Undo).
//   - SendToLibrary (Draft -> WaitingForPickup, gọi ClearUndoHistory() của TV4, rồi lib.AddSlip(shared_from_this())),
//     CompleteHandover, ProcessReturn, LibrarianCancel.
