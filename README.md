# LibCore: Hệ thống Quản lý Thư viện Đại học (C++17, kiến trúc 3 tầng)

Đồ án học phần OOPR230279.

## Build và chạy

Dự án dùng **CMake** để build. CMake đọc file `CMakeLists.txt` rồi tự sinh lệnh biên dịch phù hợp với từng hệ điều hành và trình biên dịch. Nhờ vậy cả nhóm, dù dùng Windows, macOS hay Linux, VS Code hay IDE khác, đều build bằng **cùng một bộ lệnh**.

`CMakeLists.txt` tạo ra 3 chương trình:

| Chương trình | Là gì | Mã nguồn |
|---|---|---|
| `Manage_University_Library` | Ứng dụng console cho Độc giả và Thủ thư | `src/main.cpp` + `src/presentation/` |
| `unit_tests` | Chạy toàn bộ test, chỉ dùng `FakeClock` và `FakeStorage` | `tests/test_*.cpp` |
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
  domain/                 Tầng Domain Core (thư viện domain_core) - KHÔNG I/O, KHÔNG đồng hồ hệ thống
    common/               OperationResult, StatusEnums, IIdentifiable, IToCSV, DomainUtils
    ports/                IClock, IStorage (interface để đảo chiều phụ thuộc)
    time/                 DateOnly, TimeOnly, Shift (Value Object)
    books/                Book, Textbook, Thesis, ReferenceBook
    people/               Person, Reader, Student, Lecturer, Librarian
    borrowing/            BorrowingSlip
    Library.h             Aggregate Root
    Library.cpp           Phần lõi (TV1)
    LibraryAdmin.cpp      Phần quản trị & thống kê (TV6)
  infrastructure/         SystemClock, CsvStorage, ConsolePlatform
  presentation/           ConsoleHelper, ReaderProgram, LibrarianProgram
  main.cpp                Composition Root
tests/
  TestFramework.h         Macro CHECK / CHECK_THROWS dùng chung
  fakes/                  FakeClock, FakeStorage (viết tay)
  test_main.cpp           Bộ chạy test chung
  test_*.cpp              Mỗi thành viên một file test
  lifetime_log_demo.cpp   Minh họa vòng đời MC2
translation_csharp/       Bản dịch 4 lớp sang C# + bảng so sánh ngữ nghĩa
docs/                     Sơ đồ, CRC, Ownership Map, hồ sơ D1-D7
```

**Quy tắc phụ thuộc:** `presentation -> infrastructure -> domain`. Domain không bao giờ `#include` file của hai tầng kia. `#include` luôn ghi đường dẫn tính từ `src/`, ví dụ `#include "domain/books/Book.h"`.

## Phân công

| TV | Domain Core | Infrastructure / Presentation / C# | Test |
|---|---|---|---|
| 1 | `borrowing/BorrowingSlip`, `Library.cpp`, `common/OperationResult.h` | Điều phối kiến trúc, Ownership Map | `test_library_core.cpp`, `lifetime_log_demo.cpp` |
| 2 | `common/IIdentifiable.h`, `IToCSV.h`, `StatusEnums`, `books/*` | `Book.cs`, `Textbook.cs`, `SEMANTIC_COMPARISON.md` | `test_books.cpp` |
| 3 | `people/Person`, `Reader`, `Student`, `Lecturer` | `presentation/ReaderProgram` | `test_readers.cpp` |
| 4 | `time/*`, `ports/IClock.h`, `people/Librarian` | `infrastructure/SystemClock`, `IClock.cs`, `Shift.cs` | `fakes/FakeClock.h`, `test_time.cpp` |
| 5 | `ports/IStorage.h`, `common/DomainUtils` | `infrastructure/CsvStorage`, `CMakeLists.txt`, CI | `fakes/FakeStorage.h`, `test_storage.cpp` |
| 6 | `LibraryAdmin.cpp` (8 hàm quản trị/thống kê) | `ConsolePlatform`, `ConsoleHelper`, `LibrarianProgram`, `main.cpp` | `test_library_admin.cpp` |

Mỗi file đều có dòng `// Phụ trách: TVx` ở đầu và `TODO(TVx)` ghi việc cần làm.

## Thứ tự làm (theo phụ thuộc)

1. **Đợt 1 (nền móng, merge sớm nhất):** TV4 `DateTime`, `FakeClock` · TV2 `StatusEnums` · TV5 `DomainUtils`, `FakeStorage`
2. **Đợt 2:** TV2 cây `Book` · TV3 cây `Reader` · TV4 `Shift`, `Librarian`
3. **Đợt 3:** TV1 `BorrowingSlip`, `Library.cpp` · TV6 `LibraryAdmin.cpp`
4. **Đợt 4:** TV5 `CsvStorage` · TV4 `SystemClock` · TV3 `ReaderProgram` · TV6 UI Thủ thư, `main.cpp`
5. **Đợt 5:** bản dịch C#, tài liệu `docs/`, kịch bản demo

Trong lúc chờ đợt trước, hãy viết test và tài liệu cho phần của mình.

## Quy trình làm việc với Git

1. Không ai push thẳng lên `main`. Mọi thay đổi đi qua Pull Request, cần 1 người review và CI xanh.
2. Tạo nhánh từ `main` mới nhất:
   ```bash
   git switch main && git pull
   git switch -c feature/tv2-book-hierarchy
   ```
3. Tên nhánh: `feature/tvX-mo-ta-ngan`, `fix/tvX-mo-ta-ngan`, `docs/tvX-mo-ta-ngan`.
4. Commit nhỏ, mô tả rõ: `feat(books): validate năm xuất bản`, `test(readers): nộp nợ âm`, `fix(slip): chặn chuyển trạng thái sai`.
5. Cập nhật nhánh từ `main` mỗi ngày (`git pull --rebase origin main`) để tránh xung đột dồn lại.
6. **Header (`.h`) là hợp đồng chung.** Muốn đổi chữ ký hàm public thì báo cả nhóm trước khi sửa.
