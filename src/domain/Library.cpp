// Phụ trách: TV2 (MC2 - Vòng đời, sở hữu & RAII) - Maintainer của Library

#include "domain/Library.h"

// TODO(TV2): cài đặt nhóm [TV2] trong Library.h:
//   - Constructor, NormalizeKey, Find*, AddSlip (gọi NotifyEvent SLIP_SUBMITTED của TV6), GetAllWaitingForPickupSlip,
//     GetIndividual*, GetReaderHistory.
//   - AddBook / AddReader / AddLibrarian nhận unique_ptr (std::move), đồng bộ map sở hữu và vector thứ tự.
//   - RemoveBook: từ chối nếu sách còn nằm trong bất kỳ phiếu nào (chống dangling Book*).
//   - RemoveReader: chỉ khi hết nợ, hết sách đang mượn; xóa phiếu của độc giả TRƯỚC rồi mới hủy Reader.
//   - AdjustBookStatusWhenInterupted: phục hồi sách Reserved bị treo khi chương trình tắt giữa chừng.
// Phụ trách: TV3 (MC3 - Hành vi nhiều biến thể)
