// Phụ trách: TV6

#include "presentation/LibrarianProgram.h"
#include "presentation/ConsoleHelper.h"
#include "domain/common/DomainUtils.h"
#include "domain/people/Lecturer.h"
#include "domain/books/ReferenceBook.h"
#include "domain/people/Student.h"
#include "domain/books/Textbook.h"
#include "domain/books/Thesis.h"
#include "domain/report/ReportExporter.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

LibrarianProgram::LibrarianProgram(Librarian* librarian, Library& lib)
    : user(librarian), library(lib)
{
    if (librarian == nullptr)
    {
        throw std::invalid_argument("Không thể xác định được User!");
    }
}

std::unique_ptr<Reader> LibrarianProgram::PromptCreateReader() const
{
    std::cout << "[HỆ THỐNG] Các loại độc giả:\n [ST]: Sinh viên\n [LT]: Giảng viên\n\n";
    std::string readerType = ConsoleHelper::ChooseOption("[INPUT] Chọn loại độc giả: ", { "ST", "LT" });

    while (true)
    {
        try
        {
            std::string id = ConsoleHelper::InputLine("[INPUT] Nhập mã định danh cá nhân (ID): ");
            std::string name = ConsoleHelper::InputLine("[INPUT] Nhập tên cá nhân: ");
            std::string phone = ConsoleHelper::InputLine("[INPUT] Nhập số điện thoại cá nhân: ");

            if (readerType == "ST")
            {
                std::string major = ConsoleHelper::InputLine("[INPUT] Nhập chuyên ngành đào tạo: ");
                return std::make_unique<Student>(id, name, phone, 0, major);
            }
            std::string faculty = ConsoleHelper::InputLine("[INPUT] Nhập khoa / viện công tác: ");
            return std::make_unique<Lecturer>(id, name, phone, 0, faculty);
        }
        catch (const std::invalid_argument& ex)
        {
            std::cout << "[LỖI] " << ex.what() << " Vui lòng nhập lại!\n\n";
        }
    }
}

std::unique_ptr<Book> LibrarianProgram::PromptCreateBook() const
{
    std::cout << "[HỆ THỐNG] Các loại sách:\n [RB]: Sách tham khảo\n [TB]: Giáo trình\n [TH]: Luận văn\n\n";
    std::string bookType = ConsoleHelper::ChooseOption("[INPUT] Chọn loại sách: ", { "RB", "TB", "TH" });

    while (true)
    {
        try
        {
            std::string id = ConsoleHelper::InputLine("[INPUT] Nhập mã sách (ID): ");
            std::string name = ConsoleHelper::InputLine("[INPUT] Nhập tên sách: ");
            std::string author = ConsoleHelper::InputLine("[INPUT] Nhập tác giả: ");
            DateOnly publishDate = DateOnly::ParseExact(
                DomainUtils::Trim(ConsoleHelper::InputLine("[INPUT] Nhập ngày xuất bản (dd/MM/yyyy): "))
            );
            std::string location = ConsoleHelper::InputLine("[INPUT] Nhập vị trí kệ sách: ");
            DateOnly today = this->library.GetClock().Today();

            if (bookType == "TB")
            {
                std::string subject = ConsoleHelper::InputLine("[INPUT] Nhập môn học của giáo trình : ");
                return std::make_unique<Textbook>(id, name, author, publishDate, today, location, BookStatus::Available, subject);
            }
            if (bookType == "TH")
            {
                std::string major = ConsoleHelper::InputLine("[INPUT] Nhập chuyên ngành của luận văn: ");
                std::string advisor = ConsoleHelper::InputLine("[INPUT] Nhập giảng viên hướng dẫn: ");
                std::string degree = ConsoleHelper::InputLine("[INPUT] Nhập bậc đào tạo (Kỹ sư / Thạc sĩ / Tiến sĩ): ");
                return std::make_unique<Thesis>(id, name, author, publishDate, today, location, BookStatus::Available, major, advisor, degree);
            }

            std::string field = ConsoleHelper::InputLine("[INPUT] Nhập lĩnh vực nghiên cứu của sách: ");
            std::string uniqueChoice = ConsoleHelper::ChooseOption("[INPUT] Đây có phải sách độc bản không (Y/N): ", { "Y", "N" });
            RBClassify classify = (uniqueChoice == "Y") ? RBClassify::Unique : RBClassify::Not_Unique;
            return std::make_unique<ReferenceBook>(id, name, author, publishDate, today, location, BookStatus::Available, field, classify);
        }
        catch (const std::invalid_argument& ex)
        {
            std::cout << "[LỖI] " << ex.what() << " Vui lòng nhập lại!\n\n";
        }
    }
}

void LibrarianProgram::HandOverBookAtCounter()
{
    std::string id = ConsoleHelper::InputLine("[INPUT] Nhập ID của độc giả: ");
    auto slips = this->library.GetIndividualWaitingForPickupSlips(id);

    if (slips.empty())
    {
        std::cout << "[HỆ THỐNG] Độc giả này không có phiếu nào đang chờ nhận sách!" << std::endl;
        return;
    }

    std::cout << "[HỆ THỐNG] Danh sách các phiếu đang chờ nhận sách của độc giả " << id << ":" << std::endl;
    ConsoleHelper::PrintSlipList(slips);
    std::cout << std::endl;

    int index = ConsoleHelper::ChooseIndex(
        "[INPUT] Nhập STT phiếu muốn giao (Từ 1 đến " + std::to_string(slips.size()) + "): ",
        static_cast<int>(slips.size())
    );
    auto chosenSlip = slips[static_cast<size_t>(index - 1)];

    std::cout << "[XÁC NHẬN] Chọn cách xử lý phiếu này:\n"
              << " [1]: Giao sách cho độc giả.\n"
              << " [2]: Hủy phiếu này (sách được trả lại kệ).\n"
              << " [3]: Quay lại, chưa xử lý phiếu.\n\n";

    std::string input = ConsoleHelper::ChooseOption("[INPUT] Nhập lựa chọn của bạn: ", { "1", "2", "3" });
    if (input == "1")
    {
        // Đi qua Library để Domain phát sự kiện SLIP_HANDED_OVER (YC3).
        OperationResult res = this->library.HandoverSlip(chosenSlip->GetID(), this->user);
        std::cout << res.message << std::endl;
        if (!res.success)
        {
            std::cout << "[HỆ THỐNG] Phiếu mượn vẫn đang ở trạng thái chờ nhận sách." << std::endl;
        }
    }
    else if (input == "2")
    {
        OperationResult res = this->library.CancelSlip(chosenSlip->GetID());
        std::cout << res.message << std::endl;
    }
    else
    {
        std::cout << "[HỆ THỐNG] Phiếu mượn vẫn đang ở trạng thái chờ nhận sách." << std::endl;
    }
}

void LibrarianProgram::ProcessBookReturn()
{
    int damagedCount = 0;
    int lostCount = 0;
    std::string id = ConsoleHelper::InputLine("[INPUT] Nhập ID của độc giả: ");
    auto slips = this->library.GetIndividualActiveSlips(id);

    if (slips.empty())
    {
        std::cout << "[HỆ THỐNG] Độc giả này không có phiếu mượn nào đang hoạt động!" << std::endl;
        return;
    }

    std::cout << "[HỆ THỐNG] Danh sách các phiếu đang mượn của độc giả " << id << ":" << std::endl;
    ConsoleHelper::PrintSlipList(slips);
    std::cout << std::endl;

    int index = ConsoleHelper::ChooseIndex(
        "[INPUT] Nhập STT phiếu muốn trả (Từ 1 đến " + std::to_string(slips.size()) + "): ",
        static_cast<int>(slips.size())
    );
    auto chosenSlip = slips[static_cast<size_t>(index - 1)];

    // Ghi nhận tình trạng từng cuốn trước, chỉ áp dụng lên sách sau khi Domain xử lý trả thành công.
    std::vector<BookStatus> newStatuses;
    for (Book* book : chosenSlip->GetBorrowBooks())
    {
        std::cout << "[XÁC NHẬN] Tình trạng cuốn [" << book->GetID() << "] " << book->GetName() << "\n"
                  << " [1]: Bình thường\n [2]: Hư hỏng\n [3]: Mất sách\n\n";
        std::string condition = ConsoleHelper::ChooseOption("[INPUT] Chọn tình trạng sách khi trả: ", { "1", "2", "3" });
        if (condition == "2")
        {
            newStatuses.push_back(BookStatus::Damaged);
            damagedCount++;
        }
        else if (condition == "3")
        {
            newStatuses.push_back(BookStatus::Lost);
            lostCount++;
        }
        else
        {
            newStatuses.push_back(BookStatus::Available);
        }
    }

    // Đi qua Library để Domain phát sự kiện SLIP_RETURNED (YC3).
    OperationResult res = this->library.ReturnSlip(chosenSlip->GetID(), damagedCount, lostCount);
    if (!res.success)
    {
        std::cout << res.message << std::endl;
        return;
    }
    const std::vector<Book*>& books = chosenSlip->GetBorrowBooks();
    for (size_t i = 0; i < books.size(); ++i)
    {
        books[i]->ChangeStatus(newStatuses[i]);
    }
    std::cout << "[THÀNH CÔNG] Đã tiếp nhận trả sách và cập nhật trạng thái sách!" << std::endl;
    if (chosenSlip->GetTotalFine() > 0)
    {
        std::cout << "[HỆ THỐNG] Tiền phạt quá hạn: " << DomainUtils::FormatNumber(chosenSlip->GetTotalFine()) << " VNĐ" << std::endl;
    }
    std::cout << "[HỆ THỐNG] Tổng nợ hiện tại của độc giả: "
              << DomainUtils::FormatNumber(chosenSlip->GetBorrower()->GetTotalDebt()) << " VNĐ" << std::endl;
}

void LibrarianProgram::CollectBookPenalty()
{
    std::string id = ConsoleHelper::InputLine("[INPUT] Nhập ID của độc giả: ");
    Reader* reader = this->library.FindReader(id);
    if (reader == nullptr)
    {
        std::cout << "[LỖI] Không tìm thấy độc giả " << id << "!" << std::endl;
        return;
    }
    if (reader->GetTotalDebt() == 0)
    {
        std::cout << "[HỆ THỐNG] Độc giả " << reader->GetID() << " không có tiền nợ." << std::endl;
        return;
    }

    std::cout << "[HỆ THỐNG] Độc giả " << reader->GetID() << " đang nợ: "
              << DomainUtils::FormatNumber(reader->GetTotalDebt()) << " VNĐ\n\n";

    while (true)
    {
        try
        {
            std::cout << "[INPUT] Nhập số tiền nộp phạt: ";
            long long amount = 0;
            if (!DomainUtils::TryParseLongLong(ConsoleHelper::ReadConsoleLine(), amount))
            {
                std::cout << "[LỖI] Vui lòng nhập một số tiền hợp lệ!" << std::endl;
                continue;
            }
            OperationResult res = this->library.CollectPenalty(reader->GetID(), amount);
            std::cout << "\n" << res.message << std::endl;
            break;
        }
        catch (const std::invalid_argument& ex)
        {
            std::cout << "[LỖI] " << ex.what() << " Vui lòng nhập lại!" << std::endl;
        }
    }
}

void LibrarianProgram::ReaderService()
{
    bool exit = false;
    while (!exit)
    {
        std::string title = "========== QUẢN LÝ ĐỘC GIẢ ==========";
        std::cout << title << "\n\n"
                  << " [1]: Tìm độc giả\n [2]: Thêm độc giả\n [3]: Chỉnh sửa số điện thoại của độc giả\n"
                  << " [4]: Xóa độc giả\n [5]: Xem danh sách phiếu mượn trễ hạn\n"
                  << " [6]: Xem danh sách độc giả còn nợ phạt\n [E]: Trở lại Menu\n\n"
                  << std::string(static_cast<size_t>(DomainUtils::Utf8Length(title)), '=') << "\n\n";

        std::string input = DomainUtils::ToUpperUtf8(DomainUtils::Trim(
            ConsoleHelper::InputLine("[HỆ THỐNG] Hãy nhập phím tắt tương ứng: ")
        ));

        if (input == "1")
        {
            std::string id = ConsoleHelper::InputLine("[INPUT] Nhập ID của độc giả: ");
            Reader* reader = this->library.FindReader(id);
            if (reader == nullptr) std::cout << "[LỖI] Không tìm thấy độc giả " << id << "!" << std::endl;
            else ConsoleHelper::PrintPersonDetails(*reader);
        }
        else if (input == "2")
        {
            auto newReader = PromptCreateReader();
            OperationResult res = this->library.AddReader(std::move(newReader));
            std::cout << res.message << std::endl;
        }
        else if (input == "3")
        {
            std::string id = ConsoleHelper::InputLine("[INPUT] Nhập ID của độc giả: ");
            if (this->library.FindReader(id) == nullptr)
            {
                std::cout << "[LỖI] Không tìm thấy độc giả " << id << "!" << std::endl;
            }
            else
            {
                while (true)
                {
                    try
                    {
                        std::string phone = ConsoleHelper::InputLine("[INPUT] Nhập số điện thoại mới: ");
                        OperationResult res = this->library.UpdateReaderPhone(id, phone);
                        std::cout << res.message << std::endl;
                        break;
                    }
                    catch (const std::invalid_argument& ex)
                    {
                        std::cout << "[LỖI] " << ex.what() << " Vui lòng nhập lại!" << std::endl;
                    }
                }
            }
        }
        else if (input == "4")
        {
            std::string id = ConsoleHelper::InputLine("[INPUT] Nhập ID của độc giả: ");
            OperationResult res = this->library.RemoveReader(id);
            std::cout << res.message << std::endl;
        }
        else if (input == "5")
        {
            auto overdue = this->library.GetOverdueSlips();
            if (overdue.empty())
            {
                std::cout << "[HỆ THỐNG] Không có phiếu mượn quá hạn nào!" << std::endl;
            }
            else
            {
                std::cout << "[HỆ THỐNG] Có " << overdue.size() << " phiếu mượn đang quá hạn:" << std::endl;
                for (const auto& item : overdue)
                {
                    std::cout << " - Phiếu #" << item.slip->GetID() << " | Độc giả "
                              << item.slip->GetBorrower()->GetName() << " (" << item.slip->GetBorrower()->GetID()
                              << ") | Quá hạn " << item.overdueDays << " ngày" << std::endl;
                }
            }
        }
        else if (input == "6")
        {
            auto debtors = this->library.GetDebtorsSorted();
            if (debtors.empty())
            {
                std::cout << "[HỆ THỐNG] Không có độc giả nào đang nợ tiền phạt!" << std::endl;
            }
            else
            {
                std::cout << "[HỆ THỐNG] Có " << debtors.size() << " độc giả đang nợ tiền phạt:" << std::endl;
                for (const Reader* r : debtors)
                {
                    std::cout << " - " << r->GetName() << " (" << r->GetID() << ") | Nợ: "
                              << DomainUtils::FormatNumber(r->GetTotalDebt()) << " VNĐ" << std::endl;
                }
            }
        }
        else if (input == "E")
        {
            std::cout << "[HỆ THỐNG] Quay lại menu chính." << std::endl;
            exit = true;
        }
        else
        {
            std::cout << "[LỖI] Phím tắt không hợp lệ!" << std::endl;
        }

        if (!exit) std::cout << std::endl;
    }
}

void LibrarianProgram::BookService()
{
    bool exit = false;
    while (!exit)
    {
        BookStats st = this->library.GetBookStats();
        std::cout << "[KHO] Tổng: " << st.total << " | Sẵn: " << st.available << " | Đặt: " << st.reserved
                  << " | Mượn: " << st.borrowed << " | Hỏng: " << st.damaged << " | Mất: " << st.lost << "\n\n";

        std::string title = "========== QUẢN LÝ KHO SÁCH ==========";
        std::cout << title << "\n\n"
                  << " [1]: In tất cả sách trong kho\n [2]: Xem sách đang được mượn\n [3]: Tìm sách\n"
                  << " [4]: Thêm sách\n [5]: Chỉnh sửa vị trí của sách\n [6]: Chỉnh sửa trạng thái của sách\n"
                  << " [7]: Xóa sách\n [E]: Trở lại Menu\n\n"
                  << std::string(static_cast<size_t>(DomainUtils::Utf8Length(title)), '=') << "\n\n";

        std::string input = DomainUtils::ToUpperUtf8(DomainUtils::Trim(
            ConsoleHelper::InputLine("[HỆ THỐNG] Hãy nhập phím tắt tương ứng: ")
        ));

        if (input == "1")
        {
            if (this->library.GetBookStorage().empty()) std::cout << "[HỆ THỐNG] Kho sách hiện đang trống!" << std::endl;
            else
            {
                std::cout << "[HỆ THỐNG] DANH SÁCH TẤT CẢ SÁCH TRONG KHO:" << std::endl;
                ConsoleHelper::PrintBookList(this->library.GetBookStorage());
            }
        }
        else if (input == "2")
        {
            int count = 0;
            for (const auto& slip : this->library.GetList_of_BorrowingSlip())
                if (slip->GetStatus() == SlipStatus::Borrowing) count += static_cast<int>(slip->GetBorrowBooks().size());

            if (count == 0) std::cout << "[HỆ THỐNG] Hiện không có sách nào đang được mượn!" << std::endl;
            else
            {
                std::cout << "[HỆ THỐNG] Có " << count << " cuốn sách đang được mượn:" << std::endl;
                for (const auto& slip : this->library.GetList_of_BorrowingSlip())
                {
                    if (slip->GetStatus() != SlipStatus::Borrowing) continue;
                    for (const Book* book : slip->GetBorrowBooks())
                    {
                        std::cout << " - [" << book->GetID() << "] " << book->GetName()
                                  << " | Người mượn: " << slip->GetBorrower()->GetName()
                                  << " (" << slip->GetBorrower()->GetID() << ")" << std::endl;
                    }
                }
            }
        }
        else if (input == "3")
        {
            std::string id = ConsoleHelper::InputLine("[INPUT] Nhập ID của sách: ");
            Book* book = this->library.FindBook(id);
            if (book == nullptr) std::cout << "[LỖI] Không tìm thấy sách " << id << "!" << std::endl;
            else ConsoleHelper::PrintBookDetails(*book);
        }
        else if (input == "4")
        {
            auto newBook = PromptCreateBook();
            OperationResult res = this->library.AddBook(std::move(newBook));
            std::cout << res.message << std::endl;
        }
        else if (input == "5")
        {
            std::string id = ConsoleHelper::InputLine("[INPUT] Nhập ID của sách: ");
            Book* book = this->library.FindBook(id);
            if (book == nullptr)
            {
                std::cout << "[LỖI] Không tìm thấy sách " << id << "!" << std::endl;
            }
            else
            {
                ConsoleHelper::PrintBookDetails(*book);
                std::cout << std::endl;
                std::string newLocation = ConsoleHelper::InputNotEmpty(
                    "[INPUT] Nhập vị trí kệ sách mới: ", "[LỖI] Vị trí sách không được để trống!"
                );
                OperationResult res = this->library.UpdateBookLocation(id, newLocation);
                std::cout << res.message << std::endl;
            }
        }
        else if (input == "6")
        {
            std::string id = ConsoleHelper::InputLine("[INPUT] Nhập ID của sách: ");
            Book* book = this->library.FindBook(id);
            if (book == nullptr)
            {
                std::cout << "[LỖI] Không tìm thấy sách " << id << "!" << std::endl;
            }
            else
            {
                ConsoleHelper::PrintBookDetails(*book);
                std::cout << "\n[HỆ THỐNG] Trạng thái mới:\n [1]: Khả dụng\n [2]: Bị hỏng\n [3]: Bị mất\n\n";
                std::string choice = ConsoleHelper::ChooseOption("[INPUT] Chọn trạng thái: ", { "1", "2", "3" });
                BookStatus newStatus = (choice == "2") ? BookStatus::Damaged
                                     : (choice == "3") ? BookStatus::Lost
                                                       : BookStatus::Available;
                OperationResult res = this->library.ChangeBookStatus(id, newStatus);
                std::cout << res.message << std::endl;
            }
        }
        else if (input == "7")
        {
            std::string id = ConsoleHelper::InputLine("[INPUT] Nhập ID của sách: ");
            OperationResult res = this->library.RemoveBook(id);
            std::cout << res.message << std::endl;
        }
        else if (input == "E")
        {
            std::cout << "[HỆ THỐNG] Quay lại menu chính." << std::endl;
            exit = true;
        }
        else
        {
            std::cout << "[LỖI] Phím tắt không hợp lệ!" << std::endl;
        }

        if (!exit) std::cout << std::endl;
    }
}

void LibrarianProgram::CreateCounterSlip()
{
    std::string id = ConsoleHelper::InputLine("[INPUT] Nhập ID của độc giả: ");
    Reader* reader = this->library.FindReader(id);
    if (reader == nullptr)
    {
        std::cout << "[LỖI] Không tìm thấy độc giả " << id << "!" << std::endl;
        return;
    }

    auto slip = std::make_shared<BorrowingSlip>(reader);
    bool exit = false;

    while (!exit)
    {
        std::string title = "========== TẠO PHIẾU MƯỢN TẠI QUẦY ==========";
        std::cout << title << "\n\n"
                  << " [1]: Tìm kiếm và thêm sách vào giỏ\n [2]: Xóa sách khỏi giỏ\n"
                  << " [3]: Xem giỏ sách hiện tại\n [4]: Hoàn tất mượn tại quầy\n [5]: Hủy tạo phiếu\n\n"
                  << std::string(static_cast<size_t>(DomainUtils::Utf8Length(title)), '=') << "\n\n"
                  << "[HỆ THỐNG] => [ Độc giả : " << reader->GetID()
                  << " | Giỏ sách : " << slip->GetBorrowBooks().size() << " cuốn ]\n";

        std::string input = DomainUtils::ToUpperUtf8(DomainUtils::Trim(
            ConsoleHelper::InputLine("[HỆ THỐNG] Hãy nhập phím tắt tương ứng: ")
        ));

        if (input == "1")
        {
            auto found = this->library.SearchBook(ConsoleHelper::InputLine("[INPUT] Nhập từ khóa tìm kiếm: "));
            if (found.empty()) std::cout << "[HỆ THỐNG] Không tìm thấy sách phù hợp!" << std::endl;
            else
            {
                std::cout << "[KẾT QUẢ] TÌM THẤY " << found.size() << " CUỐN SÁCH:" << std::endl;
                ConsoleHelper::PrintBookList(found);
                std::cout << std::endl;
                for (int idx : ConsoleHelper::InputIndexList(
                         "[INPUT] Nhập các STT sách muốn thêm vào giỏ (vd: 1, 3, 5): ",
                         static_cast<int>(found.size())))
                {
                    OperationResult res = slip->AddBook(found[static_cast<size_t>(idx - 1)]);
                    if (!res.success && !res.message.empty()) std::cout << res.message << std::endl;
                }
                std::cout << "[HỆ THỐNG] Giỏ sách hiện có " << slip->GetBorrowBooks().size() << " cuốn." << std::endl;
            }
        }
        else if (input == "2")
        {
            if (slip->GetBorrowBooks().empty()) std::cout << "[HỆ THỐNG] Giỏ sách đang trống!" << std::endl;
            else
            {
                ConsoleHelper::PrintBookList(slip->GetBorrowBooks());
                std::cout << std::endl;
                int choice = ConsoleHelper::ChooseIndex(
                    "[INPUT] Nhập STT sách muốn xóa khỏi giỏ (Từ 1 đến " + std::to_string(slip->GetBorrowBooks().size()) + "): ",
                    static_cast<int>(slip->GetBorrowBooks().size())
                );
                OperationResult res = slip->RemoveBook(choice);
                if (res.success) std::cout << "[THÀNH CÔNG] Đã xóa sách khỏi giỏ!" << std::endl;
                else std::cout << res.message << std::endl;
            }
        }
        else if (input == "3")
        {
            if (slip->GetBorrowBooks().empty()) std::cout << "[HỆ THỐNG] Giỏ sách đang trống!" << std::endl;
            else ConsoleHelper::PrintBookList(slip->GetBorrowBooks());
        }
        else if (input == "4")
        {
            OperationResult sendRes = slip->SendToLibrary(this->library, SlipStatus::WaitingForPickup);
            if (!sendRes.success)
            {
                std::cout << sendRes.message << std::endl;
            }
            else
            {
                std::cout << sendRes.message << std::endl;
                OperationResult handRes = this->library.HandoverSlip(slip->GetID(), this->user);
                if (handRes.success)
                {
                    std::cout << "[THÀNH CÔNG] Đã tạo phiếu và giao sách tại quầy!" << std::endl;
                }
                else
                {
                    std::cout << handRes.message << std::endl;
                    std::cout << "[HỆ THỐNG] Phiếu #" << slip->GetID()
                              << " đã được lưu ở trạng thái chờ nhận sách, có thể giao lại ở mục [1]." << std::endl;
                }
                exit = true;
            }
        }
        else if (input == "5")
        {
            slip->ReaderReset();
            std::cout << "[HỆ THỐNG] Đã hủy tạo phiếu mượn!" << std::endl;
            exit = true;
        }
        else
        {
            std::cout << "[LỖI] Phím tắt không hợp lệ!" << std::endl;
        }

        if (!exit) std::cout << std::endl;
    }
}

void LibrarianProgram::ExportReport()
{
    PlainTextReportFormatter plainText;
    CsvReportFormatter csv;
    MarkdownReportFormatter markdown;
    const std::vector<const IReportFormatter*> formatters = { &plainText, &csv, &markdown };

    std::cout << "[HỆ THỐNG] CHỌN ĐỊNH DẠNG BÁO CÁO:\n";
    for (size_t i = 0; i < formatters.size(); ++i)
    {
        std::cout << " [" << (i + 1) << "]: " << formatters[i]->GetFormatName()
                  << " (" << formatters[i]->GetFileExtension() << ")\n";
    }
    std::cout << std::endl;

    int choice = ConsoleHelper::ChooseIndex(
        "[INPUT] Nhập lựa chọn (1 đến " + std::to_string(formatters.size()) + "): ",
        static_cast<int>(formatters.size())
    );
    const IReportFormatter& formatter = *formatters[static_cast<size_t>(choice - 1)];

    std::string content;
    OperationResult res = ReportExporter::Export(this->library, *this->user, formatter, content);
    std::cout << res.message << std::endl;
    if (!res.success) return;

    std::cout << "\n" << content << std::endl;

    std::cout << "[HỆ THỐNG] Bạn có muốn lưu báo cáo ra file không? (Gõ Y để lưu, nhấn ENTER để bỏ qua): ";
    if (DomainUtils::ToUpperUtf8(DomainUtils::Trim(ConsoleHelper::ReadConsoleLine())) != "Y") return;

    DateOnly today = this->library.GetClock().Today();
    std::string fileName = "BaoCao_" + DomainUtils::ZeroPad(today.GetYear(), 4) +
                           DomainUtils::ZeroPad(today.GetMonth(), 2) +
                           DomainUtils::ZeroPad(today.GetDay(), 2) + formatter.GetFileExtension();
    std::ofstream file(fileName, std::ios::binary);
    if (!file)
    {
        std::cout << "[LỖI] Không thể tạo file " << fileName << "!" << std::endl;
        return;
    }
    file << content;
    std::cout << "[THÀNH CÔNG] Đã lưu báo cáo vào file " << fileName << std::endl;
}

void LibrarianProgram::DisplayGuideMenu() const
{
    std::string title = "========== BẢNG HƯỚNG DẪN SỬ DỤNG PHÍM TẮT ==========";
    std::cout << title << "\n\n"
              << " [1]: Bàn giao sách tại quầy.\n [2]: Tiếp nhận trả sách.\n [3]: Thu tiền phạt.\n"
              << " [4]: Quản lý độc giả.\n [5]: Quản lý kho sách.\n [6]: Tạo phiếu mượn tại quầy.\n"
              << " [7]: Xuất báo cáo vận hành (Plain Text / CSV / Markdown).\n"
              << " [I]: Xem thông tin người dùng.\n [H]: Mở bảng hướng dẫn sử dụng phím tắt.\n"
              << " [E]: Đăng xuất, quay lại màn hình chính.\n\n"
              << std::string(static_cast<size_t>(DomainUtils::Utf8Length(title)), '=') << std::endl;
}

void LibrarianProgram::Run()
{
    bool isRunning = true;

    std::string welcomeTitle = "========== CHÀO MỪNG ĐẾN VỚI " + DomainUtils::ToUpperUtf8(this->library.GetName()) + "! ==========";
    std::string infoTitle = " THÔNG TIN CỦA THỦ THƯ ";
    int left = std::max(0, (DomainUtils::Utf8Length(welcomeTitle) - DomainUtils::Utf8Length(infoTitle)) / 2);
    int right = std::max(0, DomainUtils::Utf8Length(welcomeTitle) - DomainUtils::Utf8Length(infoTitle) - left);

    std::cout << welcomeTitle << "\n\n"
              << std::string(static_cast<size_t>(left), '-') << infoTitle << std::string(static_cast<size_t>(right), '-') << "\n\n";
    ConsoleHelper::PrintPersonDetails(*this->user);
    std::cout << std::endl;
    DisplayGuideMenu();

    while (isRunning)
    {
        std::cout << std::endl;
        std::string input = DomainUtils::ToUpperUtf8(DomainUtils::Trim(
            ConsoleHelper::InputLine("[HỆ THỐNG] Hãy nhập phím tắt tương ứng: ")
        ));

        bool isTask = (input == "1" || input == "2" || input == "3" || input == "4" || input == "5" || input == "6" || input == "7");
        if (isTask && !this->user->CheckOnDuty(this->library.GetClock()))
        {
            std::cout << "[TỪ CHỐI] Thủ thư [" << this->user->GetID() << "] đã hết ca trực ("
                      << this->user->GetWorkShift().GetShiftInfo() << "), tự động đăng xuất!" << std::endl;
            break;
        }

        if (input == "1") HandOverBookAtCounter();
        else if (input == "2") ProcessBookReturn();
        else if (input == "3") CollectBookPenalty();
        else if (input == "4") ReaderService();
        else if (input == "5") BookService();
        else if (input == "6") CreateCounterSlip();
        else if (input == "7") ExportReport();
        else if (input == "I") ConsoleHelper::PrintPersonDetails(*this->user);
        else if (input == "H") DisplayGuideMenu();
        else if (input == "E")
        {
            std::cout << "[HỆ THỐNG] Đã đăng xuất!" << std::endl;
            isRunning = false;
        }
        else std::cout << "[LỖI] Phím tắt không hợp lệ! Hãy bấm [H] để xem hướng dẫn." << std::endl;
    }
}
