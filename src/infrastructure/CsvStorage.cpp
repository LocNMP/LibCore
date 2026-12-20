// Phụ trách: TV2


// TODO(TV2): đọc/ghi CSV UTF-8 BOM bằng RAII (ifstream/ofstream), sinh dữ liệu mẫu bằng mt19937, chỉ dùng std::make_unique.
// Phụ trách: TV2


// Phụ trách: TV2

#include "infrastructure/CsvStorage.h"

#include "domain/common/DomainUtils.h"
#include "domain/people/Lecturer.h"
#include "domain/people/Librarian.h"
#include "domain/Library.h"
#include "domain/books/ReferenceBook.h"
#include "domain/time/Shift.h"
#include "domain/people/Student.h"
#include "domain/books/Textbook.h"
#include "domain/books/Thesis.h"

#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>

namespace
{
    const std::vector<std::string> LastNames = {
        "Nguyễn", "Trần", "Lê", "Phạm", "Hoàng", "Huỳnh", "Phan", "Vũ", "Võ", "Đặng", "Bùi", "Đỗ", "Hồ", "Ngô", "Dương", "Lý"
    };
    const std::vector<std::string> MidNames = {
        "Văn", "Thị", "Đình", "Quốc", "Hữu", "Đức", "Thành", "Minh", "Quang", "Ngọc", "Hải", "Xuân"
    };
    const std::vector<std::string> FirstNames = {
        "An", "Bình", "Chiến", "Dũng", "Giang", "Hải", "Khoa", "Lan", "Minh", "Nam", "Phát", "Quân",
        "Sơn", "Thắng", "Trí", "Việt", "Ánh", "Huy", "Tùng", "Bách", "Trang", "Yến"
    };
    const std::vector<std::string> Titles = { "GS.TS.", "PGS.TS.", "TS.", "ThS." };
    const std::vector<std::string> Subjects = {
        "Lập trình Hướng đối tượng", "Cấu trúc dữ liệu và Giải thuật", "Cơ sở dữ liệu nâng cao",
        "Hệ điều hành Linux", "Mạng máy tính và Truyền thông", "Kiến trúc máy tính hiện đại",
        "Trí tuệ nhân tạo", "Học máy thực hành", "Khai phá dữ liệu lớn", "An toàn thông tin mạng",
        "Lập trình Web ASP.NET", "Phát triển Ứng dụng Di động", "Kiểm thử phần mềm chuyên nghiệp",
        "Kiến trúc phần mềm hệ thống", "Hệ thống phân tán", "Điện toán đám mây", "Xử lý ảnh số",
        "Thị giác máy tính", "Xử lý ngôn ngữ tự nhiên", "Toán rời rạc ứng dụng", "Đại số tuyến tính",
        "Giải tích 1", "Xác suất thống kê", "Điện tử căn bản", "Vi điều khiển và Hệ thống nhúng",
        "Thiết kế vi mạch VLSI", "Lý thuyết điều khiển tự động", "Cơ học lưu chất",
        "Nhiệt động lực học kỹ thuật", "Nguyên lý chi tiết máy", "Thiết kế hệ thống Cơ điện tử",
        "Kỹ thuật khung gầm ô tô", "Động cơ đốt trong", "Điện ô tô chuyên sâu"
    };
    const std::vector<std::string> Fields = {
        "Khoa học Máy tính", "Trí tuệ Nhân tạo và Robot", "Khoa học Dữ liệu và Big Data",
        "Mạng Máy tính và An ninh mạng", "Kỹ thuật Điện tử và Viễn thông", "Hệ thống Nhúng và IoT",
        "Công nghệ Vi mạch và Bán dẫn", "Cơ khí Chế tạo máy", "Kỹ thuật Cơ điện tử",
        "Tự động hóa và Điều khiển thông minh", "Kỹ thuật Ô tô và Xe điện", "Công nghệ Vật liệu mới",
        "Năng lượng Tái tạo và Lưới điện thông minh", "Công nghệ Hóa học và Môi trường"
    };
    const std::vector<std::string> RefTypes = {
        "Sổ tay Tra cứu Kỹ thuật", "Từ điển Thuật ngữ Chuyên ngành", "Tài liệu Tham khảo"
    };
    const std::vector<std::string> Majors = {
        "Công nghệ Thông tin", "Kỹ thuật Phần mềm", "Hệ thống Thông tin", "An toàn Thông tin",
        "Khoa học Máy tính", "Trí tuệ Nhân tạo", "Kỹ thuật Máy tính", "Kỹ thuật Cơ điện tử",
        "Kỹ thuật Ô tô", "Kỹ thuật Cơ khí", "Kỹ thuật Điện - Điện tử", "Kỹ thuật Điều khiển và Tự động hóa"
    };
    const std::vector<std::string> Faculties = {
        "Khoa Công nghệ Thông tin", "Khoa Cơ khí Chế tạo máy",
        "Khoa Điện - Điện tử", "Khoa Cơ khí Động lực",
        "Khoa Khoa học Ứng dụng", "Khoa Kinh tế"
    };
    const std::vector<std::string> ThesisVerbs = {
        "Nghiên cứu và Phát triển", "Thiết kế và Chế tạo", "Khảo sát và Đánh giá",
        "Ứng dụng Thuật toán Tối ưu vào", "Xây dựng Mô hình Dự đoán cho",
        "Cải tiến Hiệu năng Hệ thống", "Giải pháp Nâng cao Độ tin cậy trong"
    };
    const std::vector<std::string> ThesisTargets = {
        "Hệ thống Nhận diện Khuôn mặt Thời gian thực", "Giám sát và Cảnh báo Sự cố qua mạng IoT",
        "Cân bằng Động Xe Tự hành AGV", "Quản lý Lưu lượng Mạng bằng Công nghệ SDN",
        "Chuỗi Cung ứng thông minh dùng Blockchain", "Phân đoạn Hình ảnh Y tế bằng Deep Learning",
        "Chuyển đổi Năng lượng cho Phương tiện Hybrid", "Cánh tay Robot 6 bậc tự do trong Công nghiệp",
        "Hệ thống Nhà thông minh điều khiển bằng Giọng nói", "Định vị và Dẫn đường trong Nhà không dùng GPS"
    };
    const std::vector<std::string> Degrees = { "Kỹ sư", "Thạc sĩ", "Tiến sĩ" };
    const std::vector<std::string> PhonePrefixes = { "090", "091", "098", "097", "093", "094", "086", "088", "070", "079" };

    std::string JoinPath(const std::string& dir, const std::string& file)
    {
        if (dir.empty() || dir == ".") return file;
        char last = dir.back();
        if (last == '/' || last == '\\') return dir + file;
        return dir + "/" + file;
    }
}

CsvStorage::CsvStorage(const std::string& directory)
    : bookFile(JoinPath(directory, "Books.csv")),
      readerFile(JoinPath(directory, "Readers.csv")),
      librarianFile(JoinPath(directory, "Librarians.csv")),
      slipFile(JoinPath(directory, "Slips.csv")),
      rng(static_cast<unsigned int>(std::chrono::high_resolution_clock::now().time_since_epoch().count()))
{
}

int CsvStorage::RandNext(int maxExclusive)
{
    std::uniform_int_distribution<int> dist(0, maxExclusive - 1);
    return dist(rng);
}

int CsvStorage::RandNext(int minInclusive, int maxExclusive)
{
    std::uniform_int_distribution<int> dist(minInclusive, maxExclusive - 1);
    return dist(rng);
}

std::string CsvStorage::PickRandom(const std::vector<std::string>& arr)
{
    return arr[static_cast<size_t>(RandNext(static_cast<int>(arr.size())))];
}

std::string CsvStorage::RandomName()
{
    return PickRandom(LastNames) + " " + PickRandom(MidNames) + " " + PickRandom(FirstNames);
}

std::string CsvStorage::RandomNameWithTitle()
{
    return PickRandom(Titles) + " " + RandomName();
}

std::string CsvStorage::RandomPhone()
{
    return PickRandom(PhonePrefixes) + std::to_string(RandNext(1000000, 10000000));
}

std::string CsvStorage::RandomDate()
{
    DateOnly start(1985, 1, 1);
    int totalDays = DateOnly(2024, 12, 31).DayNumber() - start.DayNumber();
    return start.AddDays(RandNext(totalDays)).ToString();
}

bool CsvStorage::FileExists(const std::string& path)
{
    std::ifstream f(path);
    return f.good();
}

std::vector<std::string> CsvStorage::ReadAllLines(const std::string& path)
{
    // RAII: std::ifstream closes automatically when exiting scope (even on exception).
    std::ifstream file(path, std::ios::in | std::ios::binary);
    if (!file.is_open())
    {
        throw std::runtime_error("Không thể mở file: " + path);
    }

    std::vector<std::string> lines;
    std::string line;
    bool firstLine = true;
    while (std::getline(file, line))
    {
        if (firstLine)
        {
            DomainUtils::StripUtf8Bom(line);
            firstLine = false;
        }
        DomainUtils::StripTrailingCR(line);
        lines.push_back(line);
    }
    return lines;
}

void CsvStorage::WriteAllLines(const std::string& path, const std::vector<std::string>& lines)
{
    // RAII: std::ofstream flushes & closes automatically on scope exit.
    std::ofstream file(path, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!file.is_open())
    {
        throw std::runtime_error("Không thể ghi file: " + path);
    }

    file << "\xEF\xBB\xBF";
    for (const std::string& line : lines)
    {
        file << line << "\r\n";
    }
}

void CsvStorage::GenerateLibrarians()
{
    std::vector<std::string> lines = {
        "LB01;Trần Tuấn Anh;0373307941;07:00;12:00",
        "LB02;Đoàn Kiến Anh;0944556677;12:00;17:00",
        "LB00;ADMIN;0999999999;00:00;23:59"
    };
    WriteAllLines(librarianFile, lines);
    std::cout << "[HỆ THỐNG] Đã khởi tạo thủ thư mặc định!\n\n";
}

void CsvStorage::GenerateReaders(int numStudents, int numLecturers)
{
    std::vector<std::string> lines;
    for (int i = 1; i <= numStudents; i++)
    {
        std::string id = "ST" + DomainUtils::ZeroPad(i, 4);
        std::string major = Majors[static_cast<size_t>(i) % Majors.size()];
        lines.push_back(id + ";" + RandomName() + ";" + RandomPhone() + ";0;" + major);
    }
    for (int i = 1; i <= numLecturers; i++)
    {
        std::string id = "LT" + DomainUtils::ZeroPad(i, 3);
        std::string faculty = Faculties[static_cast<size_t>(i) % Faculties.size()];
        lines.push_back(id + ";" + RandomNameWithTitle() + ";" + RandomPhone() + ";0;" + faculty);
    }
    WriteAllLines(readerFile, lines);
    std::cout << "[HỆ THỐNG] Đã thêm thành công " << lines.size() << " độc giả!\n\n";
}

void CsvStorage::GenerateBooks(int numTextbooks, int numRefBooks, int numTheses)
{
    std::vector<std::string> lines;
    for (int i = 1; i <= numTextbooks; i++)
    {
        std::string id = "TB" + DomainUtils::ZeroPad(i, 4);
        std::string subject = PickRandom(Subjects);
        std::string name = "Giáo trình " + subject;
        std::string location = "Kệ A" + DomainUtils::ZeroPad((i - 1) / 40 + 1, 2);
        lines.push_back(id + ";" + name + ";" + RandomNameWithTitle() + ";'" + RandomDate() + "';" + location + ";Available;" + subject);
    }
    for (int i = 1; i <= numRefBooks; i++)
    {
        std::string id = "RB" + DomainUtils::ZeroPad(i, 4);
        std::string field = PickRandom(Fields);
        std::string location = "Kệ B" + DomainUtils::ZeroPad((i - 1) / 40 + 1, 2);
        std::string name = (RandNext(100) < 30) ? ("Cẩm nang Chuyên khảo Quý hiếm " + field) : (PickRandom(RefTypes) + " " + field);
        std::string classify = DomainUtils::StartsWith(name, "Cẩm nang") ? "Unique" : "Not_Unique";
        std::string author = (RandNext(100) < 30) ? "NXB Bách Khoa" : RandomNameWithTitle();
        lines.push_back(id + ";" + name + ";" + author + ";'" + RandomDate() + "';" + location + ";Available;" + field + ";" + classify);
    }
    for (int i = 1; i <= numTheses; i++)
    {
        std::string id = "TH" + DomainUtils::ZeroPad(i, 4);
        std::string name = "Đề tài: " + PickRandom(ThesisVerbs) + " " + PickRandom(ThesisTargets) + " - Khóa " + std::to_string(RandNext(2018, 2025));
        std::string author = "SV " + RandomName();
        std::string location = "Kệ C" + DomainUtils::ZeroPad((i - 1) / 40 + 1, 2);
        lines.push_back(id + ";" + name + ";" + author + ";'" + RandomDate() + "';" + location + ";Available;" +
                        PickRandom(Majors) + ";" + RandomNameWithTitle() + ";" + PickRandom(Degrees));
    }
    WriteAllLines(bookFile, lines);
    std::cout << "[HỆ THỐNG] Đã thêm mới " << lines.size() << " cuốn sách!\n\n";
}

void CsvStorage::EnsureDataGenerated()
{
    if (!FileExists(librarianFile))
    {
        std::cout << "[HỆ THỐNG] Không tìm thấy Librarians.csv. Đang tự động khởi tạo...\n";
        GenerateLibrarians();
    }
    if (!FileExists(readerFile))
    {
        std::cout << "[HỆ THỐNG] Không tìm thấy Readers.csv. Đang tự động khởi tạo...\n";
        GenerateReaders(100, 5);
    }
    if (!FileExists(bookFile))
    {
        std::cout << "[HỆ THỐNG] Không tìm thấy Books.csv. Đang tự động khởi tạo...\n";
        GenerateBooks(1000, 1000, 1000);
    }
}

void CsvStorage::Save(const Library& lib)
{
    std::vector<std::string> bookLines;
    for (const Book* book : lib.GetBookStorage()) bookLines.push_back(book->ToCSV());
    WriteAllLines(bookFile, bookLines);

    std::vector<std::string> readerLines;
    for (const Reader* reader : lib.GetList_of_Reader()) readerLines.push_back(reader->ToCSV());
    WriteAllLines(readerFile, readerLines);

    std::vector<std::string> librarianLines;
    for (const Librarian* librarian : lib.GetList_of_Librarian()) librarianLines.push_back(librarian->ToCSV());
    WriteAllLines(librarianFile, librarianLines);

    std::vector<std::string> slipLines;
    for (const auto& slip : lib.GetList_of_BorrowingSlip()) slipLines.push_back(slip->ToCSV());
    WriteAllLines(slipFile, slipLines);
}

void CsvStorage::Load(Library& lib)
{
    EnsureDataGenerated();
    LoadBooks(lib);
    LoadReaders(lib);
    LoadLibrarians(lib);
    LoadSlips(lib);
}

void CsvStorage::LoadBooks(Library& lib)
{
    if (!FileExists(bookFile)) return;
    DateOnly today = lib.GetClock().Today();

    for (const std::string& line : ReadAllLines(bookFile))
    {
        if (DomainUtils::IsNullOrWhiteSpace(line)) continue;
        std::vector<std::string> data = DomainUtils::Split(line, ';');
        if (data.size() < 7) continue;

        std::string id = DomainUtils::Trim(data[0]);
        DateOnly publishDate = DateOnly::ParseExact(DomainUtils::RemoveQuote(data[3]));
        BookStatus status = ParseBookStatus(DomainUtils::Trim(data[5]));

        if (DomainUtils::StartsWith(id, "TB"))
        {
            lib.AddBook(std::make_unique<Textbook>(id, data[1], data[2], publishDate, today, data[4], status, data[6]));
        }
        else if (DomainUtils::StartsWith(id, "RB") && data.size() >= 8)
        {
            RBClassify classify = ParseRBClassify(DomainUtils::Trim(data[7]));
            lib.AddBook(std::make_unique<ReferenceBook>(id, data[1], data[2], publishDate, today, data[4], status, data[6], classify));
        }
        else if (DomainUtils::StartsWith(id, "TH") && data.size() >= 9)
        {
            lib.AddBook(std::make_unique<Thesis>(id, data[1], data[2], publishDate, today, data[4], status, data[6], data[7], data[8]));
        }
    }
}

void CsvStorage::LoadReaders(Library& lib)
{
    if (!FileExists(readerFile)) return;

    for (const std::string& line : ReadAllLines(readerFile))
    {
        if (DomainUtils::IsNullOrWhiteSpace(line)) continue;
        std::vector<std::string> data = DomainUtils::Split(line, ';');
        if (data.size() < 5) continue;

        std::string id = DomainUtils::Trim(data[0]);
        long long debt = 0;
        if (!DomainUtils::TryParseLongLong(DomainUtils::Trim(data[3]), debt))
        {
            throw std::invalid_argument("Không thể đọc số nợ của độc giả: " + id);
        }

        if (DomainUtils::StartsWith(id, "ST"))
        {
            lib.AddReader(std::make_unique<Student>(id, data[1], data[2], debt, data[4]));
        }
        else if (DomainUtils::StartsWith(id, "LT"))
        {
            lib.AddReader(std::make_unique<Lecturer>(id, data[1], data[2], debt, data[4]));
        }
    }
}

void CsvStorage::LoadLibrarians(Library& lib)
{
    if (!FileExists(librarianFile)) return;

    for (const std::string& line : ReadAllLines(librarianFile))
    {
        if (DomainUtils::IsNullOrWhiteSpace(line)) continue;
        std::vector<std::string> data = DomainUtils::Split(DomainUtils::Trim(line), ';');
        if (data.size() < 5) continue;

        Shift shift(TimeOnly::Parse(DomainUtils::Trim(data[3])), TimeOnly::Parse(DomainUtils::Trim(data[4])));
        lib.AddLibrarian(std::make_unique<Librarian>(
            DomainUtils::Trim(data[0]), DomainUtils::Trim(data[1]), DomainUtils::Trim(data[2]), shift
        ));
    }
}

void CsvStorage::LoadSlips(Library& lib)
{
    if (!FileExists(slipFile)) return;

    for (const std::string& line : ReadAllLines(slipFile))
    {
        if (DomainUtils::IsNullOrWhiteSpace(line)) continue;
        std::vector<std::string> data = DomainUtils::Split(line, ';');
        if (data.size() < 8) continue;

        std::string slipId = DomainUtils::Trim(data[0]);
        Reader* borrower = lib.FindReader(DomainUtils::Trim(data[1]));
        if (borrower == nullptr) continue;

        Librarian* approver = nullptr;
        if (!DomainUtils::Trim(data[2]).empty())
        {
            approver = lib.FindLibrarian(DomainUtils::Trim(data[2]));
        }

        SlipStatus status = ParseSlipStatus(DomainUtils::Trim(data[3]));

        std::optional<DateOnly> borrowDate;
        std::optional<DateOnly> dueDate;
        std::optional<DateOnly> returnDate;

        if (!DomainUtils::RemoveQuote(data[4]).empty()) borrowDate = DateOnly::ParseExact(DomainUtils::RemoveQuote(data[4]));
        if (!DomainUtils::RemoveQuote(data[5]).empty()) dueDate = DateOnly::ParseExact(DomainUtils::RemoveQuote(data[5]));
        if (!DomainUtils::RemoveQuote(data[6]).empty()) returnDate = DateOnly::ParseExact(DomainUtils::RemoveQuote(data[6]));

        long long totalFine = 0;
        if (!DomainUtils::TryParseLongLong(DomainUtils::Trim(data[7]), totalFine))
        {
            throw std::invalid_argument("Không thể đọc tiền phạt của phiếu: " + slipId);
        }

        std::vector<Book*> books;
        if (data.size() > 8 && !DomainUtils::Trim(data[8]).empty())
        {
            for (const std::string& bookId : DomainUtils::Split(data[8], ','))
            {
                Book* book = lib.FindBook(DomainUtils::Trim(bookId));
                if (book != nullptr) books.push_back(book);
            }
        }

        auto slip = std::make_shared<BorrowingSlip>(
            slipId, borrower, approver, status, borrowDate, dueDate, returnDate, totalFine, books
        );

        if (status == SlipStatus::Borrowing || status == SlipStatus::WaitingForPickup)
        {
            borrower->IncreaseBorrowAmount(static_cast<int>(books.size()));
        }

        lib.AddSlip(std::move(slip));
    }
}
