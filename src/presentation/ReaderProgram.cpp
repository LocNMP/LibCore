// Phụ trách: TV4

#include "presentation/ReaderProgram.h"
#include "presentation/ConsoleHelper.h"
#include "domain/common/DomainUtils.h"

#include <algorithm>
#include <exception>
#include <iostream>
#include <stdexcept>

ReaderProgram::ReaderProgram(Reader* reader, Library& lib)
    : user(reader), library(lib)
{
    if (reader == nullptr)
    {
        throw std::invalid_argument("Không thể xác định được User!");
    }
    // Tạo giỏ ngay khi dựng đối tượng: mọi hàm (kể cả ClearBookBox gọi trước Run) luôn có giỏ hợp lệ.
    this->bookBox = std::make_shared<BorrowingSlip>(this->user);
}

void ReaderProgram::DetailView(const std::vector<Book*>& books)
{
    if (books.empty()) return;

    std::cout << std::endl;
    std::cout << "[HỆ THỐNG] Bạn có muốn xem chi tiết thông tin của cuốn sách nào không? (Gõ Y để xem, nhấn ENTER để bỏ qua): ";
    if (DomainUtils::ToUpperUtf8(DomainUtils::Trim(ConsoleHelper::ReadConsoleLine())) != "Y") return;
    std::cout << std::endl;

    while (true)
    {
        std::string indexInput = ConsoleHelper::InputLine(
            "[HỆ THỐNG] Nhập STT cuốn sách muốn xem (1 đến " + std::to_string(books.size()) + "), hoặc nhập chữ để thoát: "
        );

        int index = 0;
        if (!DomainUtils::TryParseInt(indexInput, index))
        {
            std::cout << "[HỆ THỐNG] Đã thoát chế độ xem chi tiết." << std::endl;
            break;
        }
        if (index < 1 || index > static_cast<int>(books.size()))
        {
            std::cout << "[LỖI] Số thứ tự không hợp lệ! Vui lòng nhập lại.\n\n";
            continue;
        }

        std::cout << "[HỆ THỐNG] THÔNG TIN CHI TIẾT CUỐN SÁCH BẠN CHỌN\n\n"
                  << std::string(48, '=') << "\n\n";
        ConsoleHelper::PrintBookDetails(*books[static_cast<size_t>(index - 1)]);
        std::cout << "\n" << std::string(48, '=') << "\n\n";
    }
}

void ReaderProgram::DisplayBookBoxStatus() const
{
    int canBorrow = this->user->GetMaxBorrowAmount() - this->user->GetCurrBorrowAmount();
    std::cout << "[HỆ THỐNG] => [ Giỏ sách : " << this->bookBox->GetBorrowBooks().size()
              << " | Số sách còn có thể mượn : " << canBorrow << " ]" << std::endl;
}

void ReaderProgram::DisplayBookBox()
{
    if (this->bookBox->GetBorrowBooks().empty())
    {
        std::cout << "[THÔNG BÁO] Giỏ sách hiện đang trống! Hãy bấm [F] để tìm và thêm sách." << std::endl;
        return;
    }
    std::cout << "[HỆ THỐNG] CHI TIẾT GIỎ SÁCH HIỆN TẠI:" << std::endl;
    ConsoleHelper::PrintBookList(this->bookBox->GetBorrowBooks());
    DetailView(this->bookBox->GetBorrowBooks());
}

void ReaderProgram::SearchBook()
{
    std::string key = ConsoleHelper::InputLine("[INPUT] Nhập từ khóa bạn cần tìm kiếm (Tên, tác giả...): ");
    this->searchResult = this->library.SearchBook(key);

    if (this->searchResult.empty())
    {
        std::cout << "[KẾT QUẢ] Không tìm thấy tài liệu phù hợp!" << std::endl;
        return;
    }

    SortBookByNameLength();
    std::cout << "[KẾT QUẢ] TÌM THẤY " << this->searchResult.size() << " CUỐN SÁCH:" << std::endl;
    ConsoleHelper::PrintBookList(this->searchResult);
    DetailView(this->searchResult);
}

void ReaderProgram::ShowHistory(const std::string& request) const
{
    int limit = 5;
    std::string numPart = DomainUtils::Trim(request.substr(1));
    if (!DomainUtils::IsNullOrWhiteSpace(numPart))
    {
        int parsed = 0;
        limit = DomainUtils::TryParseInt(numPart, parsed) ? parsed : 5;
    }
    if (limit <= 0) limit = 5;

    auto history = this->library.GetReaderHistory(this->user->GetID(), limit);
    if (history.empty())
    {
        std::cout << "[HỆ THỐNG] Bạn chưa có lịch sử mượn sách nào!" << std::endl;
        return;
    }

    std::cout << "[HỆ THỐNG] LỊCH SỬ " << history.size() << " PHIẾU GẦN NHẤT:" << std::endl;
    ConsoleHelper::PrintSlipList(history);
}

void ReaderProgram::DisplayGuideMenu() const
{
    std::string title = "========== BẢNG HƯỚNG DẪN SỬ DỤNG PHÍM TẮT ==========";
    std::cout << title << "\n\n"
              << " [F]: Tìm kiếm tài liệu mới (Đổi mới danh sách tìm kiếm).\n"
              << " [A]: Thêm sách từ danh sách tìm kiếm vào giỏ đặt trước (Ví dụ: 1, 3).\n"
              << " [R]: Xóa bớt sách khỏi giỏ sách theo STT.\n"
              << " [U]: Hoàn tác thao tác thêm/xóa sách gần nhất trong giỏ.\n"
              << " [V]: Xem chi tiết các cuốn sách trong giỏ hiện tại.\n"
              << " [S]: Tạo yêu cầu đặt trước và gửi lên hệ thống thư viện.\n"
              << " [C]: Xóa sạch toàn bộ giỏ sách làm lại từ đầu.\n"
              << " [H / H Số]: Xem lịch sử mượn sách (Mặc định: 5 phiếu gần nhất).\n"
              << " [M]: Mở lại Bảng hướng dẫn phím tắt này.\n"
              << " [E]: Đăng xuất, quay lại màn hình chính.\n\n"
              << std::string(static_cast<size_t>(DomainUtils::Utf8Length(title)), '=') << std::endl;
}

void ReaderProgram::AddBookToSlip()
{
    if (this->searchResult.empty())
    {
        std::cout << "[LỖI] Chưa có kết quả tìm kiếm! Vui lòng bấm [F] để tìm sách trước." << std::endl;
        return;
    }

    std::cout << "[TÌM KIẾM] DANH SÁCH SÁCH TÌM THẤY:" << std::endl;
    ConsoleHelper::PrintBookList(this->searchResult);
    std::cout << std::endl;

    std::vector<int> indices = ConsoleHelper::InputIndexList(
        "[INPUT] Nhập STT các cuốn sách muốn thêm (cách nhau bởi dấu phẩy, ví dụ: 1, 3): ",
        static_cast<int>(this->searchResult.size())
    );

    for (int index : indices)
    {
        OperationResult res = this->bookBox->AddBook(this->searchResult[static_cast<size_t>(index - 1)]);
        if (!res.success && !res.message.empty())
        {
            std::cout << res.message << std::endl;
        }
    }
    std::cout << "[HỆ THỐNG] Nhấn [V] để xem lại tình hình giỏ sách hiện tại." << std::endl;
}

void ReaderProgram::RemoveBookFromSlip()
{
    if (this->bookBox->GetBorrowBooks().empty())
    {
        std::cout << "[THÔNG BÁO] Giỏ sách đang trống, không có gì để xóa!" << std::endl;
        return;
    }

    std::cout << "[HỆ THỐNG] CÁC CUỐN SÁCH TRONG GIỎ:" << std::endl;
    ConsoleHelper::PrintBookList(this->bookBox->GetBorrowBooks());
    std::cout << std::endl;

    std::vector<int> indices = ConsoleHelper::InputIndexList(
        "[INPUT] Nhập STT cuốn sách bạn muốn xóa khỏi giỏ (Ví dụ: 1, 2): ",
        static_cast<int>(this->bookBox->GetBorrowBooks().size())
    );

    std::sort(indices.begin(), indices.end(), std::greater<int>());
    indices.erase(std::unique(indices.begin(), indices.end()), indices.end());

    for (int index : indices)
    {
        OperationResult res = this->bookBox->RemoveBook(index);
        if (!res.success && !res.message.empty())
        {
            std::cout << res.message << std::endl;
        }
    }
    std::cout << "[HỆ THỐNG] Nhấn [V] để xem lại tình hình giỏ sách hiện tại." << std::endl;
}

void ReaderProgram::UndoLastCartAction()
{
    // Luật hoàn tác nằm trọn trong Domain (BorrowingSlip); tầng này chỉ gọi và in kết quả.
    OperationResult res = this->bookBox->UndoLastCartAction();
    std::cout << res.message << std::endl;
    if (res.success)
    {
        std::cout << "[HỆ THỐNG] Nhấn [V] để xem lại tình hình giỏ sách hiện tại." << std::endl;
    }
}

void ReaderProgram::SaveSlip()
{
    OperationResult res = this->bookBox->SendToLibrary(this->library, SlipStatus::WaitingForPickup);
    std::cout << res.message << std::endl;
    if (res.success)
    {
        this->bookBox = std::make_shared<BorrowingSlip>(this->user);
    }
}

void ReaderProgram::ClearBookBox()
{
    if (this->bookBox->GetBorrowBooks().empty())
    {
        std::cout << "[HỆ THỐNG] Giỏ sách vốn đã trống!" << std::endl;
        return;
    }
    this->bookBox->ReaderReset();
    std::cout << "[HỆ THỐNG] Đã dọn sạch toàn bộ giỏ sách hiện tại!" << std::endl;
}

bool ReaderProgram::ExitSession()
{
    // Hỏi xác nhận trước khi thoát: thoát sẽ hủy giỏ chưa gửi và xóa lịch sử hoàn tác,
    // nên bấm nhầm [E] mà không hỏi thì [U] cũng không cứu lại được.
    if (!this->bookBox->GetBorrowBooks().empty())
    {
        std::cout << "[CẢNH BÁO] Giỏ sách còn " << this->bookBox->GetBorrowBooks().size()
                  << " cuốn chưa gửi. Đăng xuất sẽ hủy giỏ và trả sách lại kệ!" << std::endl;
    }
    std::string answer = DomainUtils::ToUpperUtf8(DomainUtils::Trim(
        ConsoleHelper::InputLine("[XÁC NHẬN] Bạn có chắc muốn đăng xuất? (Gõ Y để đồng ý, nhấn ENTER để ở lại): ")
    ));
    if (answer != "Y")
    {
        std::cout << "[HỆ THỐNG] Đã hủy đăng xuất, tiếp tục phiên làm việc." << std::endl;
        return false;
    }

    bool hadBooks = !this->bookBox->GetBorrowBooks().empty();
    // Luôn làm mới giỏ khi thoát: trả sách về kệ (nếu có) và xóa sạch lịch sử hoàn tác.
    this->bookBox->ReaderReset();
    if (hadBooks)
    {
        std::cout << "[HỆ THỐNG] Giỏ sách chưa gửi đã được hủy, sách được trả lại kệ." << std::endl;
    }
    std::cout << "[HỆ THỐNG] Đã đăng xuất!" << std::endl;
    return true;
}

void ReaderProgram::SortBookByNameLength()
{
    std::sort(this->searchResult.begin(), this->searchResult.end(), [](const Book* a, const Book* b) {
        return DomainUtils::Utf8Length(a->GetName()) < DomainUtils::Utf8Length(b->GetName());
    });
}

void ReaderProgram::Run()
{
    bool exitFlag = false;

    std::string welcomeTitle = "========== CHÀO MỪNG ĐẾN VỚI " + DomainUtils::ToUpperUtf8(this->library.GetName()) + "! ==========";
    std::string infoTitle = " THÔNG TIN CỦA ĐỘC GIẢ ";
    int left = std::max(0, (DomainUtils::Utf8Length(welcomeTitle) - DomainUtils::Utf8Length(infoTitle)) / 2);
    int right = std::max(0, DomainUtils::Utf8Length(welcomeTitle) - DomainUtils::Utf8Length(infoTitle) - left);

    std::cout << welcomeTitle << "\n\n"
              << std::string(static_cast<size_t>(left), '-') << infoTitle << std::string(static_cast<size_t>(right), '-') << "\n\n";
    ConsoleHelper::PrintPersonDetails(*this->user);
    std::cout << std::endl;
    DisplayGuideMenu();

    while (!exitFlag)
    {
        std::cout << std::endl;
        DisplayBookBoxStatus();
        std::string input = DomainUtils::ToUpperUtf8(DomainUtils::Trim(
            ConsoleHelper::InputLine("[HỆ THỐNG] Hãy nhập phím tắt tương ứng: ")
        ));

        // Domain ném ngoại lệ khi gặp lỗi không lường trước: bắt tại đây để in thông báo và
        // giữ phiên độc giả chạy tiếp, thay vì để lỗi thoát ra main() làm dừng cả chương trình.
        try
        {
            if (input == "F") SearchBook();
            else if (input == "A") AddBookToSlip();
            else if (input == "R") RemoveBookFromSlip();
            else if (input == "U") UndoLastCartAction();
            else if (input == "V") DisplayBookBox();
            else if (input == "S") SaveSlip();
            else if (input == "C") ClearBookBox();
            else if (DomainUtils::StartsWith(input, "H")) ShowHistory(input);
            else if (input == "M") DisplayGuideMenu();
            else if (input == "E") exitFlag = ExitSession();
            else std::cout << "[LỖI] Phím tắt không hợp lệ! Hãy bấm [M] để xem hướng dẫn." << std::endl;
        }
        catch (const std::exception& ex)
        {
            std::cout << "[LỖI] Thao tác không thực hiện được: " << ex.what() << std::endl;
            std::cout << "[HỆ THỐNG] Nhấn [V] để kiểm tra lại giỏ sách hiện tại." << std::endl;
        }
    }
}
