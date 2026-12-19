# LibCore: Hệ thống Quản lý Thư viện Đại học (C++17, kiến trúc 3 tầng)

Đồ án học phần OOPR230279. Nhóm 6 thành viên, mỗi người làm chủ một trụ cột: **MC1, MC2, MC3** (bắt buộc) và **YC1, YC2, YC3** (tự chọn).

| Mã | Yêu cầu (ngôn ngữ nghiệp vụ) |
|---|---|
| MC1 | Đối tượng luôn hợp lệ: tài liệu, độc giả, phiếu mượn hợp lệ ngay khi tạo; phiếu đi đúng 5 trạng thái; thao tác vi phạm bị từ chối an toàn |
| MC2 | Vòng đời & sở hữu tường minh: rõ ai sở hữu gì; cấm xóa tài liệu còn trong lịch sử phiếu; tệp dữ liệu luôn được đóng an toàn |
| MC3 | Hành vi nhiều biến thể: luật mượn và mức phạt đổi theo loại tài liệu, loại độc giả; thêm loại mới không phải sửa luồng chung |
| YC1 | Hoàn tác thao tác giỏ đặt trước gần nhất, có kiểm tra lại khi khôi phục; khóa lịch sử khi đã gửi phiếu |
| YC2 | Thủ thư trong ca xuất báo cáo tổng hợp dạng Văn bản / CSV / Markdown mà không đổi dữ liệu |
| YC3 | Tự động thông báo 5 mốc nghiệp vụ tới các kênh đã đăng ký; gắn/gỡ kênh linh hoạt |

## Build và chạy

Dự án dùng **CMake** để build. CMake đọc file `CMakeLists.txt` rồi tự sinh lệnh biên dịch phù hợp với từng hệ điều hành và trình biên dịch. Nhờ vậy cả nhóm, dù dùng Windows, macOS hay Linux, VS Code hay IDE khác, đều build bằng **cùng một bộ lệnh**.

`CMakeLists.txt` có 5 target: 2 thư viện `domain_core`, `infrastructure` và 3 chương trình:

| Chương trình | Là gì | Mã nguồn |
|---|---|---|
| `Manage_University_Library` | Ứng dụng console cho Độc giả và Thủ thư | `src/main.cpp` + `src/presentation/` |
| `unit_tests` | Chạy 8 suite test, chỉ dùng 3 fake viết tay `FakeClock`, `FakeStorage`, `FakeNotifier` | `tests/test_*.cpp` |
| `lifetime_log_demo` | Minh họa vòng đời đối tượng (MC2) | `tests/lifetime_log_demo.cpp` |

> Hiện các file `.cpp` còn trống nên cả 3 chương trình chạy xong là thoát ngay, `unit_tests` in ra `0 checks, 0 failed`. Đây là bình thường.

### Bước 1: Cài trình biên dịch C++17 và CMake (chỉ làm một lần)

**Windows** (dùng MSYS2):
1. Cài [MSYS2](https://www.msys2.org/).
2. Mở **MSYS2 UCRT64** và chạy:
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
   ```
3. Thêm `C:\msys64\ucrt64\bin` vào biến môi trường **Path** của Windows, rồi mở lại terminal.

**macOS:**
```bash
xcode-select --install    # trình biên dịch clang
brew install cmake ninja  # cần Homebrew: https://brew.sh
```

**Linux (Ubuntu/Debian):**
```bash
sudo apt install build-essential cmake ninja-build
```

Kiểm tra đã cài xong (mọi hệ điều hành):
```bash
g++ --version     # hoặc clang++ --version trên macOS
cmake --version   # cần 3.16 trở lên
ninja --version
```

### Bước 2: Build và chạy (lệnh giống nhau trên mọi hệ điều hành)

Mở terminal tại thư mục gốc của repo:

```bash
cmake -S . -B build -G Ninja     # chỉ cần chạy lại khi CMakeLists.txt thay đổi
cmake --build build              # biên dịch; chạy lại mỗi khi sửa code
ctest --test-dir build --output-on-failure   # chạy unit_tests và lifetime_log_demo
```

Chạy từng chương trình:

| | Windows | macOS / Linux |
|---|---|---|
| Ứng dụng | `.\build\Manage_University_Library.exe` | `./build/Manage_University_Library` |
| Unit test | `.\build\unit_tests.exe` | `./build/unit_tests` |
| Demo MC2 | `.\build\lifetime_log_demo.exe` | `./build/lifetime_log_demo` |

Nếu build lỗi lạ sau khi `git pull`, hãy xóa thư mục `build/` rồi chạy lại từ lệnh đầu tiên.

### Bật Sanitizer (macOS / Linux / WSL, giống CI)

ASan/UBSan bắt lỗi bộ nhớ và hành vi không xác định. MinGW trên Windows không hỗ trợ, nên người dùng Windows chạy trong WSL hoặc xem kết quả trên CI.

```bash
cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DENABLE_SANITIZERS=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

### Dùng với VS Code

Repo có sẵn `.vscode/extensions.json`. Khi mở thư mục, VS Code sẽ gợi ý cài hai extension:
- **C/C++** (`ms-vscode.cpptools`): gợi ý code, báo lỗi, debug.
- **CMake Tools** (`ms-vscode.cmake-tools`): build và chạy bằng nút bấm.

Sau khi cài, mở Command Palette (`Ctrl+Shift+P`, trên macOS là `Cmd+Shift+P`), chọn **CMake: Select a Kit** và chọn trình biên dịch GCC hoặc Clang vừa cài. Thanh trạng thái phía dưới sẽ có nút **Build**, nút chọn chương trình cần chạy và nút **Run ▶**.

Không muốn dùng extension thì cứ chạy các lệnh ở Bước 2 trong terminal của VS Code. Kết quả giống hệt.

### CI trên GitHub

Mỗi lần push lên `main` hoặc mở Pull Request, GitHub Actions (`.github/workflows/ci.yml`) build trên Ubuntu với `-Wall -Wextra` + ASan/UBSan rồi chạy `unit_tests` và `lifetime_log_demo`. Xem kết quả ở tab **Actions** của repo hoặc ngay trong Pull Request.

## Cấu trúc thư mục

```
src/
  domain/                   Tầng Domain Core (thư viện domain_core) - KHÔNG I/O, KHÔNG đồng hồ hệ thống
    common/                 OperationResult, StatusEnums, IIdentifiable, IToCSV, DomainUtils
    ports/                  IClock, IStorage (interface để đảo chiều phụ thuộc)
    time/                   DateOnly, TimeOnly, Shift (Value Object)
    books/                  Book, Textbook, Thesis, ReferenceBook
    people/                 Person, Reader, Student, Lecturer, Librarian
    borrowing/              BorrowingSlip (máy trạng thái) + BorrowingSlipCart.cpp (giỏ & Undo YC1)
    report/                 IReportFormatter, 3 formatter, ReportExporter (YC2)
    events/                 LibraryEvent, INotificationListener (YC3)
    Library.h               Aggregate Root (mỗi nhóm hàm cài đặt ở 1 file .cpp riêng bên dưới)
    Library.cpp             Lõi sở hữu, xóa an toàn, phục hồi (TV2)
    LibraryGuards.cpp       Chốt chặn quản trị kho & thu phạt (TV1)
    LibrarySearch.cpp       Tra cứu đa hình (TV3)
    LibraryStats.cpp        Thống kê & xác thực thủ thư (TV5)
    LibraryEvents.cpp       Thông báo sự kiện & xử lý phiếu tại quầy (TV6)
  infrastructure/           SystemClock, CsvStorage, ConsolePlatform, ConsoleNotifier
  presentation/             ConsoleHelper, ReaderProgram, LibrarianProgram
  main.cpp                  Composition Root + AutoSaveGuard
tests/
  TestFramework.h           Macro CHECK / CHECK_THROWS dùng chung
  TestSuites.h              Khai báo 8 suite bắt buộc
  test_main.cpp             Chạy 8 suite
  fakes/                    FakeClock, FakeStorage, FakeNotifier (viết tay)
  test_mc*/test_yc*/...     Mỗi người một hoặc vài file test riêng
  lifetime_log_demo.cpp     Minh họa vòng đời MC2
translation_csharp/         Bản dịch 4 lớp sang C# + bảng so sánh ngữ nghĩa
docs/                       Sơ đồ, CRC, Ownership Map, hồ sơ D1-D9
```

**Quy tắc phụ thuộc:** `presentation -> infrastructure -> domain`. Domain không bao giờ `#include` file của hai tầng kia; Domain chỉ khai báo interface (`IClock`, `IStorage`, `INotificationListener`, `IReportFormatter`). `#include` luôn ghi đường dẫn tính từ `src/`, ví dụ `#include "domain/books/Book.h"`.

## Phân công

| TV | Trụ cột | Domain Core | Infrastructure / Presentation / C# / Build | Test |
|---|---|---|---|---|
| 1 | **MC1** | `borrowing/BorrowingSlip.cpp` (máy trạng thái), `common/OperationResult.h`, `StatusEnums`, `LibraryGuards.cpp` | Điều phối kiến trúc, gom D2 | `test_mc1_slip_invariants.cpp` |
| 2 | **MC2** | `Library.h` (maintainer), `Library.cpp`, `ports/IStorage.h`, `common/DomainUtils` | `CsvStorage`, `CMakeLists.txt`, CI, khung test | `fakes/FakeStorage.h`, `test_mc2_*.cpp`, `lifetime_log_demo.cpp` |
| 3 | **MC3** | `common/IIdentifiable.h`, `IToCSV.h`, `books/*`, `LibrarySearch.cpp` | `Book.cs`, `Textbook.cs` | `test_mc1_book_invariants.cpp`, `test_mc3_polymorphism.cpp` |
| 4 | **YC1** | `people/Person`, `Reader`, `Student`, `Lecturer`, `borrowing/BorrowingSlipCart.cpp` (Undo) | `ReaderProgram` (phím `[U]`) | `test_mc1_reader_invariants.cpp`, `test_yc1_cart_undo.cpp` |
| 5 | **YC2** | `report/*`, `time/*`, `ports/IClock.h`, `people/Librarian`, `LibraryStats.cpp` | `SystemClock`, `IClock.cs`, `Shift.cs` | `fakes/FakeClock.h`, `test_value_objects.cpp`, `test_yc2_report.cpp` |
| 6 | **YC3** | `events/*`, `LibraryEvents.cpp` | `ConsoleNotifier`, `ConsolePlatform`, `ConsoleHelper`, `LibrarianProgram`, `main.cpp` | `fakes/FakeNotifier.h`, `test_yc3_notification.cpp` |

Mỗi file đều có dòng `// Phụ trách: TVx` ở đầu và `TODO(TVx)` ghi việc cần làm. Hai header dùng chung (`Library.h`, `BorrowingSlip.h`) chia sẵn mục `[TVx]`, còn phần cài đặt nằm ở file `.cpp` riêng của từng người nên không ai phải sửa chung một file.

## Thứ tự làm (theo phụ thuộc)

Ai cũng code được phần của mình ngay. Thứ tự dưới đây là **thứ tự merge**: phần sau cần phần trước có trên `main` mới chạy test được.

1. **Đợt 1 (nền móng):** TV5 `DateTime`, `FakeClock` · TV1 `StatusEnums` · TV2 `DomainUtils`, `FakeStorage` · TV6 `LibraryEvent`, `FakeNotifier`
2. **Đợt 2 (thực thể):** TV3 cây `Book` · TV4 cây `Person → Reader → Student/Lecturer` · TV5 `Shift`, `Librarian`
3. **Đợt 3 (nghiệp vụ):** TV1 `BorrowingSlip.cpp` → TV4 `BorrowingSlipCart.cpp` · TV2 `Library.cpp` · TV1 `LibraryGuards.cpp` · TV3 `LibrarySearch.cpp` · TV5 `LibraryStats.cpp` · TV6 `LibraryEvents.cpp`
4. **Đợt 4 (báo cáo, hạ tầng, giao diện):** TV5 `ReportExporter`, `SystemClock` · TV2 `CsvStorage`, `lifetime_log_demo` · TV6 `ConsoleNotifier`, UI Thủ thư, `main.cpp` · TV4 `ReaderProgram`
5. **Đợt 5:** bản dịch C#, hồ sơ `docs/`, kịch bản demo

Trong lúc chờ đợt trước, hãy viết test và tài liệu cho phần của mình.

## Quy trình làm việc với Git

1. Không ai push thẳng lên `main`. Mọi thay đổi đi qua Pull Request, cần 1 người review và CI xanh.
2. Tạo nhánh từ `main` mới nhất:
   ```bash
   git switch main && git pull
   git switch -c feat/mc3-book-hierarchy
   ```
3. Tên nhánh theo trụ cột: `feat/mc1-slip`, `feat/yc1-undo`, `fix/mc2-remove-reader`, `docs/yc2-report`... Mỗi người chỉ làm trên nhánh của mình, commit bằng đúng tài khoản sinh viên, không push hộ code của nhau.
4. Commit nhỏ, mô tả rõ: `feat(books): validate năm xuất bản`, `test(readers): nộp nợ âm`, `fix(slip): chặn chuyển trạng thái sai`.
5. Cập nhật nhánh từ `main` mỗi ngày (`git pull --rebase origin main`) để tránh xung đột dồn lại.
6. **Header (`.h`) là hợp đồng chung.** Muốn đổi chữ ký hàm public thì báo cả nhóm trước khi sửa.
