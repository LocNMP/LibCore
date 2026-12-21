// Giao diện web (tùy chọn): Composition Root của bản web, tương ứng src/main.cpp của bản console.
// Cách chạy: Library_Web [cổng, mặc định 8080] [thư mục dữ liệu CSV, mặc định "."]

#include "domain/Library.h"
#include "domain/common/DomainUtils.h"
#include "infrastructure/ConsoleNotifier.h"
#include "infrastructure/ConsolePlatform.h"
#include "infrastructure/CsvStorage.h"
#include "infrastructure/SystemClock.h"
#include "web/HttpServer.h"
#include "web/WebApp.h"
#include "web/WebNotifier.h"

#include <atomic>
#include <csignal>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>

namespace {
    const std::string LibraryName = "Thư viện Trường Đại học Công Nghệ Kỹ thuật TP.HCM";

    std::atomic<bool> stopRequested{ false };

    void OnStopSignal(int) {
        stopRequested = true;
    }

    std::string FindWebDirectory() {
        const std::string fromBuild = LIBRARY_WEB_DIR;   // do CMakeLists.txt truyền vào
        return std::ifstream(fromBuild + "/index.html") ? fromBuild : "web";
    }

    // RAII: dù thoát bình thường hay do ngoại lệ, giỏ chưa gửi được trả về kệ rồi dữ liệu mới được lưu.
    struct ShutdownGuard {
        WebApp& app;
        const Library& library;
        IStorage& storage;
        bool serverStarted = false;

        ~ShutdownGuard() {
            // Không mở được cổng nghĩa là có thể một bản khác đang chạy: đừng ghi đè dữ liệu của nó.
            if (!serverStarted) return;
            try {
                app.CloseAllSessions();
                storage.Save(library);
                std::cout << "\n[HỆ THỐNG] Đã lưu dữ liệu. Tạm biệt!" << std::endl;
            } catch (const std::exception& ex) {
                std::cout << "\n[LỖI] Không thể lưu dữ liệu: " << ex.what() << std::endl;
            }
        }
    };
}

int main(int argc, char* argv[]) {
    ConsolePlatform::InitUtf8Console();

    int port = 8080;
    if (argc > 1 && !DomainUtils::TryParseInt(argv[1], port)) {
        std::cout << "[LỖI] Cổng không hợp lệ. Cách dùng: Library_Web [cổng] [thư mục dữ liệu]" << std::endl;
        return 1;
    }

    try {
        SystemClock clock;
        CsvStorage storage(argc > 2 ? argv[2] : ".");
        // Hai kênh khai báo TRƯỚC library nên sống lâu hơn library.
        ConsoleNotifier consoleNotifier;
        WebNotifier webNotifier;
        Library library(LibraryName, clock);

        storage.Load(library);
        library.AdjustBookStatusWhenInterupted();
        library.AddNotificationListener(&consoleNotifier);
        library.AddNotificationListener(&webNotifier);

        WebApp app(library, storage, webNotifier, FindWebDirectory());
        HttpServer server(port, [&app](const HttpRequest& request) { return app.Handle(request); });

        std::signal(SIGINT, OnStopSignal);
        std::signal(SIGTERM, OnStopSignal);
#ifdef SIGBREAK
        std::signal(SIGBREAK, OnStopSignal);   // Ctrl + Break trên Windows
#endif

        ShutdownGuard guard{ app, library, storage };
        server.Run(stopRequested, [port, &guard] {
            guard.serverStarted = true;
            std::cout << "[HỆ THỐNG] Mở trình duyệt tại: http://localhost:" << port << "\n"
                      << "[HỆ THỐNG] Nhấn Ctrl + C để lưu dữ liệu và tắt." << std::endl;
        });
    } catch (const std::exception& ex) {
        std::cout << "[LỖI NGHIÊM TRỌNG] " << ex.what() << std::endl;
        return 1;
    }
    return 0;
}
