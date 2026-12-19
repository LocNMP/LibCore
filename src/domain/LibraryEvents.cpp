// Phụ trách: TV6 (YC3 - Thông báo sự kiện nghiệp vụ)

#include "domain/Library.h"

// TODO(TV6): cài đặt nhóm [TV6] trong Library.h:
//   - AddNotificationListener (bỏ qua nullptr, chặn đăng ký trùng), RemoveNotificationListener.
//   - NotifyEvent: gửi LibraryEvent tới mọi listener đã đăng ký.
//   - HandoverSlip / ReturnSlip / CancelSlip: tìm phiếu, gọi CompleteHandover / ProcessReturn / LibrarianCancel
//     của BorrowingSlip, bắt ngoại lệ thành OperationResult::Fail, thành công thì phát SLIP_HANDED_OVER /
//     SLIP_RETURNED / SLIP_CANCELLED kèm clock.Today() và mã độc giả.
