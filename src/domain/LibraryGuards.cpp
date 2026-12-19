// Phụ trách: TV1 (MC1 - chốt chặn quản trị kho & thu phạt)

#include "domain/Library.h"

// TODO(TV1): cài đặt nhóm [TV1] trong Library.h:
//   - ChangeBookStatus: cấm đổi tay sách đang Reserved/Borrowed.
//   - UpdateBookLocation, UpdateReaderPhone: kiểm tra tồn tại, để constructor/setter Domain tự kiểm tra hợp lệ.
//   - CollectPenalty: từ chối số tiền <= 0 hoặc vượt nợ; thành công thì gọi NotifyEvent PENALTY_COLLECTED (của TV6).
