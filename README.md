# LibCore: Hệ thống Quản lý Thư viện Đại học

Đồ án học phần Lập trình Hướng đối tượng (OOPR230279), viết bằng **C++17**.

Hệ thống mô phỏng việc mượn trả sách ở thư viện đại học: độc giả tìm sách và gửi phiếu đặt trước, thủ thư bàn giao, nhận trả, thu phạt, quản lý kho và xuất báo cáo. Đồ án có hai giao diện dùng chung phần xử lý và dữ liệu: **console** và **web**.

- [Chức năng](#chức-năng)
- [Cài đặt và build](#cài-đặt-và-build)
- [Chạy bản console](#chạy-bản-console)
- [Chạy bản web](#chạy-bản-web)
- [Phân công](#phân-công)

## Chức năng

### Độc giả

- Tìm sách theo mã, tên, tác giả, vị trí kệ, môn học, chuyên ngành... và xem chi tiết từng cuốn.
- Thêm, bỏ sách trong giỏ đặt trước, làm trống giỏ.
- **Hoàn tác** các thao tác thêm hoặc bỏ sách gần nhất. Sách được khôi phục về đúng vị trí cũ trong giỏ.
- Gửi phiếu đặt trước và xem lịch sử mượn.

### Thủ thư

- Bàn giao sách, hủy phiếu, nhận trả và ghi tình trạng từng cuốn (bình thường, hỏng, mất).
- Lập phiếu mượn ngay tại quầy.
- Thu tiền phạt, xem phiếu quá hạn và danh sách độc giả còn nợ.
- Quản lý độc giả: tìm, thêm, đổi số điện thoại, xóa.
- Quản lý kho sách: thống kê, tìm, thêm, đổi vị trí, đổi trạng thái, xóa.
- **Xuất báo cáo** dạng văn bản, CSV hoặc Markdown.

### Hệ thống tự xử lý

- **Áp dụng luật mượn** theo loại độc giả và loại sách:

  | Độc giả | Số sách tối đa | Thời hạn | Giảm phạt quá hạn |
  |---|---|---|---|
  | Sinh viên | 5 cuốn | 14 ngày | Không |
  | Giảng viên | 15 cuốn | 45 ngày | 50% |

  | Sách | Phạt quá hạn mỗi ngày | Điều kiện riêng |
  |---|---|---|
  | Giáo trình | 5.000đ | Không |
  | Sách tham khảo | 20.000đ | Sách độc bản chỉ đọc tại chỗ |
  | Luận văn | 25.000đ | Sinh viên chỉ mượn được luận văn đúng chuyên ngành |

- **Tính tiền phạt** khi trả sách: phạt quá hạn, cộng 100.000đ mỗi cuốn hỏng và 200.000đ mỗi cuốn mất. Độc giả còn nợ thì chưa được mượn thêm.
- **Thông báo** khi phiếu được gửi, bàn giao, trả, hủy và khi thu tiền phạt.
- **Kiểm tra ca trực:** thủ thư chỉ đăng nhập được trong ca của mình.
- **Chặn thao tác không an toàn**, ví dụ xóa sách còn nằm trong phiếu mượn hoặc xóa độc giả còn nợ.
- **Lưu dữ liệu** vào file CSV.

## Cài đặt và build

Cần trình biên dịch C++17, CMake 3.16 trở lên và Ninja. Không cần thư viện ngoài.

**Windows:** cài [MSYS2](https://www.msys2.org/), mở **MSYS2 UCRT64** và chạy lệnh dưới. Sau đó thêm `C:\msys64\ucrt64\bin` vào biến môi trường **Path** rồi mở lại terminal.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

**macOS** (cần [Homebrew](https://brew.sh)):

```bash
xcode-select --install
brew install cmake ninja
```

**Ubuntu / Debian:**

```bash
sudo apt install build-essential cmake ninja-build
```

**Build** tại thư mục gốc của đồ án, một lần cho cả hai bản console và web:

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

**Chạy test** (không bắt buộc), kết quả đúng là `100% tests passed`:

```bash
ctest --test-dir build --output-on-failure
```

### Tài khoản dùng thử

Lần chạy đầu, chương trình tự tạo dữ liệu mẫu trong thư mục đang đứng. Đăng nhập chỉ cần mã, không có mật khẩu.

| Vai trò | Mã |
|---|---|
| Sinh viên | `ST0001` đến `ST0100` |
| Giảng viên | `LT001` đến `LT005` |
| Thủ thư | `LB00` (cả ngày), `LB01` (07:00–12:00), `LB02` (12:00–17:00) |

> Không chạy bản console và bản web cùng lúc, vì hai bản dùng chung file dữ liệu và sẽ ghi đè lên nhau.

## Chạy bản console

| Windows | macOS / Linux |
|---|---|
| `.\build\Manage_University_Library.exe` | `./build/Manage_University_Library` |

1. Chọn `1` để đăng nhập độc giả hoặc `2` để đăng nhập thủ thư, rồi nhập mã.
2. Bảng phím tắt hiện ra sau khi đăng nhập. Gõ phím tương ứng để dùng từng chức năng.
3. Gõ `E` để đăng xuất, gõ `E` lần nữa ở màn hình chính để lưu dữ liệu và thoát.

## Chạy bản web

| Windows | macOS / Linux |
|---|---|
| `.\build\Library_Web.exe` | `./build/Library_Web` |

1. Giữ terminal mở và vào <http://localhost:8080> bằng trình duyệt.
2. Chọn **Độc giả** hoặc **Thủ thư**, rồi nhập mã. Có thể mở hai tab để dùng hai vai cùng lúc.
3. Nhấn **Ctrl + C** trong terminal để lưu dữ liệu và tắt.

Nếu cổng 8080 đang bận, thêm số cổng khác vào sau lệnh, ví dụ `.\build\Library_Web.exe 9000`, rồi mở <http://localhost:9000>.

## Phân công

| Thành viên | Chức năng đã làm |
|---|---|
| [@Thinhgia0710](https://github.com/Thinhgia0710) | Vòng đời phiếu mượn (gửi, bàn giao, trả, hủy), tính tiền phạt, thu phạt, các chốt chặn khi quản lý kho |
| [@huynhtrongkhoi61-lgtm](https://github.com/huynhtrongkhoi61-lgtm) | Quản lý dữ liệu trung tâm, thêm và xóa an toàn, lưu và nạp file CSV, cấu hình build |
| [@tankynonolive-collab](https://github.com/tankynonolive-collab) | Các loại sách và luật mượn riêng, tìm kiếm sách, bản dịch C# của `Book` và `Textbook` |
| [@LocNMP](https://github.com/LocNMP) | Các loại độc giả, giỏ sách và hoàn tác, giao diện console của độc giả, giao diện web |
| [@vminh123123-web](https://github.com/vminh123123-web) | Báo cáo ba định dạng, ca trực, thống kê, phiếu quá hạn, bản dịch C# của `IClock` và `Shift` |
| [@duy011007](https://github.com/duy011007) | Thông báo sự kiện, giao diện console của thủ thư, màn hình đăng nhập |
