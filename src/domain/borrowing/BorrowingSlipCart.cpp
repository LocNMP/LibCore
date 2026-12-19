// Phụ trách: TV4 (YC1 - Hoàn tác giỏ đặt trước)

#include "domain/borrowing/BorrowingSlip.h"

// TODO(TV4): cài đặt nhóm [TV4 - YC1] trong BorrowingSlip.h:
//   - AddBook: dùng ValidateCanAddBook (TV1), thêm sách, đổi sách sang Reserved, tăng hạn mức, đẩy CartAction{Add} vào undoStack.
//   - RemoveBook: kiểm tra Draft & chỉ số, trả sách về Available, giảm hạn mức, đẩy CartAction{Remove, vị trí cũ}.
//   - ReaderReset: trả toàn bộ sách về Available, xóa giỏ, gọi ClearUndoHistory().
//   - CanUndoCartAction / UndoLastCartAction:
//       + Hoàn tác Add  -> bỏ đúng cuốn đó ra, trả Available, giảm hạn mức.
//       + Hoàn tác Remove -> kiểm tra lại bằng ValidateCanAddBook (sách có thể đã bị người khác đặt),
//                           rồi chèn lại đúng vị trí cũ; nếu bị từ chối thì trả OperationResult::Fail và GIỮ nguyên giỏ.
//   - ClearUndoHistory, operator+= / operator-= (gọi lại AddBook / RemoveBook).
