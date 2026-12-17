// Phụ trách: TV6
// Composition Root DUY NHẤT: nối SystemClock + CsvStorage vào Library.

// TODO(TV6):
//   1. ConsolePlatform::InitUtf8Console();
//   2. Tạo SystemClock, CsvStorage, Library; gọi storage.Load(lib) và lib.AdjustBookStatusWhenInterupted();
//   3. Tạo AutoSaveGuard (RAII) để luôn gọi storage.Save(lib) kể cả khi có ngoại lệ;
//   4. Vòng lặp menu: đăng nhập Độc giả (ReaderProgram) / Thủ thư (LibrarianProgram) / Thoát.

int main()
{
    return 0;
}
