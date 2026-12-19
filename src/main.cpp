#include "domain/common/DomainUtils.h"
#include "domain/Library.h"
#include "infrastructure/ConsoleNotifier.h"
#include "infrastructure/ConsolePlatform.h"
#include "infrastructure/CsvStorage.h"
#include "infrastructure/SystemClock.h"
#include "presentation/ConsoleHelper.h"
#include "presentation/LibrarianProgram.h"
#include "presentation/ReaderProgram.h"

#include <exception>
#include <iostream>
#include <string>

namespace
{
    const std::string LibraryName = "Thư viện Trường Đại học Công Nghệ Kỹ thuật TP.HCM";

    // RAII guard: đảm bảo luôn gọi storage.Save(library) kể cả khi có ngoại lệ unwinding main().
    struct AutoSaveGuard
    {
        const Library& library;
        IStorage& storage;

        AutoSaveGuard(const Library& lib, IStorage& st)
            : library(lib), storage(st)
        {
        }

        AutoSaveGuard(const AutoSaveGuard&) = delete;
        AutoSaveGuard& operator=(const AutoSaveGuard&) = delete;

        ~AutoSaveGuard()
        {
            std::cout << "[HỆ THỐNG] Đang lưu dữ liệu trước khi thoát..." << std::endl;
            try
            {
                storage.Save(library);
                std::cout << "[HỆ THỐNG] Đã lưu dữ liệu ra file thành công!" << std::endl;
            }
            catch (const std::exception& ex)
            {
                std::cout << "[LỖI] Không thể lưu dữ liệu: " << ex.what() << std::endl;
            }
        }
    };

    void LoginAsReader(Library& lib)
    {
        std::string id = DomainUtils::Trim(ConsoleHelper::InputLine("[HỆ THỐNG] Nhập ID độc giả: "));
        Reader* reader = lib.FindReader(id);
        if (reader == nullptr)
        {
            std::cout << "[LỖI] Không tìm thấy độc giả có mã [" << id << "]! Đăng nhập thất bại." << std::endl;
            return;
        }

        std::cout << "[THÀNH CÔNG] Đăng nhập thành công! Chào mừng " << reader->GetName()
                  << " (" << reader->GetID() << ")!\n\n";
        ReaderProgram program(reader, lib);
        program.Run();
    }

    void LoginAsLibrarian(Library& lib)
    {
        std::string id = DomainUtils::Trim(ConsoleHelper::InputLine("[HỆ THỐNG] Nhập ID thủ thư: "));
        Librarian* librarian = nullptr;
        OperationResult auth = lib.AuthenticateLibrarian(id, librarian);
        if (!auth.success)
        {
            std::cout << auth.message << std::endl;
            return;
        }

        std::cout << "[THÀNH CÔNG] Đăng nhập thành công! Chào mừng thủ thư " << librarian->GetName()
                  << " (" << librarian->GetID() << ")!\n\n";
        LibrarianProgram program(librarian, lib);
        program.Run();
    }
}

// Composition Root DUY NHẤT: nối SystemClock + CsvStorage + ConsoleNotifier vào Library.
int main()
{
    ConsolePlatform::InitUtf8Console();

    SystemClock systemClock;
    CsvStorage csvStorage(".");
    ConsoleNotifier notifier; // Khai báo TRƯỚC lib để sống lâu hơn lib
    Library lib(LibraryName, systemClock);
    lib.AddNotificationListener(&notifier);

    std::cout << "[HỆ THỐNG] Đang tải dữ liệu từ hệ thống...\n\n";
    try
    {
        csvStorage.Load(lib);
        std::cout << "[HỆ THỐNG] Đã tải toàn bộ dữ liệu thành công!" << std::endl;
    }
    catch (const std::exception& ex)
    {
        std::cout << "[LỖI NGHIÊM TRỌNG] Không thể tải dữ liệu (" << ex.what()
                  << "). Chương trình dừng để tránh ghi đè file dữ liệu hiện có!" << std::endl;
        return 1;
    }

    int fixedCount = lib.AdjustBookStatusWhenInterupted();
    if (fixedCount > 0)
    {
        std::cout << "[HỆ THỐNG] Đã tự động khôi phục " << fixedCount
                  << " cuốn sách bị kẹt trạng thái Reserved về Available." << std::endl;
    }

    {
        AutoSaveGuard saveGuard(lib, csvStorage);
        try
        {
            bool isRunning = true;
            while (isRunning)
            {
                std::cout << std::endl;
                std::string title = "========== " + DomainUtils::ToUpperUtf8(lib.GetName()) + " ==========";
                std::cout << title << "\n\n"
                          << " [1]: Đăng nhập với tư cách Độc giả.\n"
                          << " [2]: Đăng nhập với tư cách Thủ thư.\n"
                          << " [E]: Thoát chương trình.\n\n"
                          << std::string(static_cast<size_t>(DomainUtils::Utf8Length(title)), '=') << "\n\n";

                std::string choice = DomainUtils::ToUpperUtf8(DomainUtils::Trim(
                    ConsoleHelper::InputLine("[HỆ THỐNG] Hãy chọn: ")
                ));

                if (std::cin.eof())
                {
                    break;
                }

                if (choice == "1") LoginAsReader(lib);
                else if (choice == "2") LoginAsLibrarian(lib);
                else if (choice == "E") isRunning = false;
                else std::cout << "[LỖI] Lựa chọn không hợp lệ! Vui lòng chọn 1, 2 hoặc E." << std::endl;
            }
        }
        catch (const std::exception& ex)
        {
            std::cout << "\n[LỖI NGHIÊM TRỌNG] Chương trình gặp sự cố ngoài dự kiến: " << ex.what() << "\n\n";
        }
    }

    std::cout << "\n[HỆ THỐNG] Tạm biệt!\n\n";
    return 0;
}
