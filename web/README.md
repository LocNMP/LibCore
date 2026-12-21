# Giao diện web (tùy chọn)

Một giao diện thứ hai cho cùng một hệ thống. Bản web **không sửa** `src/domain`, `src/infrastructure` hay bản console: nó là một chương trình riêng, gọi vào `Library` giống như `ReaderProgram` và `LibrarianProgram`.

## Build và chạy

Tại thư mục gốc của repo:

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

| Windows | macOS / Linux |
|---|---|
| `.\build\Library_Web.exe` | `./build/Library_Web` |

Mở trình duyệt tại <http://localhost:8080>. Nhấn **Ctrl + C** trong terminal để lưu dữ liệu và tắt.

Hai tham số tùy chọn là cổng và thư mục dữ liệu, ví dụ `Library_Web 9000 data`. Thư mục dữ liệu phải có sẵn.

**Đăng nhập thử:** độc giả `ST0001`, giảng viên `LT001`, thủ thư `LB00` (trực cả ngày).

Mỗi tab trình duyệt là một phiên riêng: mở hai tab để đóng vai độc giả và thủ thư cùng lúc. Khi độc giả gửi phiếu, tab thủ thư tự nhận thông báo sau vài giây.

## Lưu ý

- **Không chạy bản web và bản console cùng lúc** trên cùng thư mục dữ liệu: bản lưu sau sẽ ghi đè bản lưu trước.
- Chỉ dùng trên máy của mình. Máy chủ chỉ nhận kết nối từ chính máy đó, và đăng nhập không có mật khẩu (giống bản console).
- Tab không hoạt động quá 10 phút sẽ bị đăng xuất, sách trong giỏ chưa gửi được trả về kệ.

## Cấu trúc

```text
Trình duyệt (web/)  --HTTP-->  src/web/  -->  src/domain/ (Library)
                                   |
                                   +------>  src/infrastructure/ (CsvStorage, SystemClock, ConsoleNotifier)
```

| File | Vai trò |
|---|---|
| `src/web/web_main.cpp` | Composition Root: nối đồng hồ, CSV, hai kênh thông báo vào `Library` |
| `src/web/HttpServer.*`, `HttpTypes.h` | Máy chủ HTTP tối giản, không biết gì về thư viện sách |
| `src/web/WebApp.h`, `WebApp.cpp` | Bảng đường dẫn, phiên đăng nhập, phân quyền, tra cứu sách |
| `src/web/WebAppCart.cpp` | Giỏ sách, hoàn tác (YC1), gửi phiếu, lịch sử, lập phiếu tại quầy |
| `src/web/WebAppLibrarian.cpp` | Phiếu mượn, độc giả, kho sách, báo cáo (YC2) |
| `src/web/WebNotifier.*` | Thêm một kênh thông báo (YC3) bằng cách cài `INotificationListener` |
| `src/web/Json.*`, `WebJson.*` | Đổi đối tượng Domain thành JSON |
| `web/index.html`, `style.css`, `app.js` | Giao diện, không chứa luật nghiệp vụ |

## Vài quyết định thiết kế

- **Luật nghiệp vụ chỉ nằm ở Domain.** Tầng web gọi hàm rồi trả lại `OperationResult`. Ví dụ, nút "Hoàn tác" chỉ gọi `BorrowingSlip::UndoLastCartAction()`.
- **Một luồng duy nhất.** Các yêu cầu được xử lý lần lượt nên Domain không cần khóa.
- **Nhiều người dùng cùng lúc** là điều bản console không có. Giỏ chưa gửi nằm ở tầng web nên `Library` không biết tới. Vì vậy tầng web từ chối xóa một cuốn sách còn nằm trong giỏ hoặc trong lịch sử hoàn tác của phiên khác, và từ chối xóa độc giả đang đăng nhập, để không còn con trỏ treo.
- **Lưu ngay sau mỗi thao tác** làm thay đổi phiếu, độc giả hoặc sách, vì người dùng có thể đóng cửa sổ bất cứ lúc nào.
