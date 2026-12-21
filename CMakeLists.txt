# Phụ trách: TV2
# Toàn bộ file nguồn đã được liệt kê sẵn. Chỉ sửa file này khi nhóm thống nhất thêm/bớt file.

cmake_minimum_required(VERSION 3.16)
project(LibCore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer (Linux/WSL)" OFF)

function(apply_strict_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra)
        if(ENABLE_SANITIZERS)
            target_compile_options(${target_name} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer -g)
            target_link_options(${target_name} PRIVATE -fsanitize=address,undefined)
        elseif(MINGW)
            target_link_options(${target_name} PRIVATE -static-libgcc -static-libstdc++)
        endif()
    endif()
endfunction()

# 1. Domain Core: KHÔNG phụ thuộc Infrastructure hay Presentation.
add_library(domain_core STATIC
    src/domain/common/StatusEnums.cpp
    src/domain/common/DomainUtils.cpp
    src/domain/time/DateTime.cpp
    src/domain/time/Shift.cpp
    src/domain/books/Book.cpp
    src/domain/books/Textbook.cpp
    src/domain/books/Thesis.cpp
    src/domain/books/ReferenceBook.cpp
    src/domain/people/Person.cpp
    src/domain/people/Reader.cpp
    src/domain/people/Student.cpp
    src/domain/people/Lecturer.cpp
    src/domain/people/Librarian.cpp
    src/domain/borrowing/BorrowingSlip.cpp
    src/domain/borrowing/BorrowingSlipCart.cpp
    src/domain/events/LibraryEvent.cpp
    src/domain/report/ReportExporter.cpp
    src/domain/Library.cpp
    src/domain/LibraryGuards.cpp
    src/domain/LibrarySearch.cpp
    src/domain/LibraryStats.cpp
    src/domain/LibraryEvents.cpp
)
target_include_directories(domain_core PUBLIC src)
apply_strict_warnings(domain_core)

# 2. Infrastructure: cài đặt các port của Domain (IClock, IStorage, INotificationListener) và console của hệ điều hành.
add_library(infrastructure STATIC
    src/infrastructure/SystemClock.cpp
    src/infrastructure/CsvStorage.cpp
    src/infrastructure/ConsolePlatform.cpp
    src/infrastructure/ConsoleNotifier.cpp
)
target_link_libraries(infrastructure PUBLIC domain_core)
apply_strict_warnings(infrastructure)

# 3. Presentation + Composition Root (main.cpp).
add_executable(Manage_University_Library
    src/presentation/ConsoleHelper.cpp
    src/presentation/ReaderProgram.cpp
    src/presentation/LibrarianProgram.cpp
    src/main.cpp
)
target_link_libraries(Manage_University_Library PRIVATE infrastructure domain_core)
apply_strict_warnings(Manage_University_Library)

# 4. Unit tests: 8 suite, CHỈ link domain_core + 3 Fake viết tay (FakeClock, FakeStorage, FakeNotifier).
add_executable(unit_tests
    tests/test_main.cpp
    tests/test_mc1_slip_invariants.cpp
    tests/test_mc1_book_invariants.cpp
    tests/test_mc1_reader_invariants.cpp
    tests/test_mc2_ownership.cpp
    tests/test_mc2_storage_roundtrip.cpp
    tests/test_mc3_polymorphism.cpp
    tests/test_value_objects.cpp
    tests/test_yc1_cart_undo.cpp
    tests/test_yc2_report.cpp
    tests/test_yc3_notification.cpp
)
target_include_directories(unit_tests PRIVATE tests)
target_link_libraries(unit_tests PRIVATE domain_core)
apply_strict_warnings(unit_tests)

# 5. MC2 lifetime log demo.
add_executable(lifetime_log_demo
    tests/lifetime_log_demo.cpp
)
target_link_libraries(lifetime_log_demo PRIVATE domain_core)
apply_strict_warnings(lifetime_log_demo)

# 6. Giao diện web (tùy chọn): chương trình riêng, dùng chung domain_core và infrastructure với bản console.
add_executable(Library_Web
    src/web/HttpServer.cpp
    src/web/Json.cpp
    src/web/WebApp.cpp
    src/web/WebAppCart.cpp
    src/web/WebAppLibrarian.cpp
    src/web/WebJson.cpp
    src/web/WebNotifier.cpp
    src/web/web_main.cpp
)
target_compile_definitions(Library_Web PRIVATE LIBRARY_WEB_DIR="${CMAKE_SOURCE_DIR}/web")
target_link_libraries(Library_Web PRIVATE infrastructure domain_core)
if(WIN32)
    target_link_libraries(Library_Web PRIVATE ws2_32)
endif()
apply_strict_warnings(Library_Web)

enable_testing()
add_test(NAME DomainUnitTests COMMAND unit_tests)
add_test(NAME LifetimeLogDemo COMMAND lifetime_log_demo)
