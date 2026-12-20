// Phụ trách: TV6

#include "presentation/ConsoleHelper.h"
#include "domain/common/DomainUtils.h"
#include "domain/people/Librarian.h"
#include "domain/people/Reader.h"
#include "infrastructure/ConsolePlatform.h"

#include <algorithm>
#include <iostream>

std::string ConsoleHelper::ReadConsoleLine()
{
    std::string line;
    if (!std::getline(std::cin, line)) return "";
    DomainUtils::StripTrailingCR(line);
    return line;
}

std::string ConsoleHelper::InputLine(const std::string& message)
{
    std::cout << message;
    std::string value = ReadConsoleLine();
    std::cout << std::endl;
    return value;
}

std::string ConsoleHelper::InputNotEmpty(const std::string& message, const std::string& errorMessage)
{
    std::cout << message;
    std::string value = ReadConsoleLine();
    while (DomainUtils::IsNullOrWhiteSpace(value))
    {
        std::cout << errorMessage << std::endl;
        std::cout << message;
        value = ReadConsoleLine();
    }
    std::cout << std::endl;
    return value;
}

std::string ConsoleHelper::ChooseOption(const std::string& message, const std::vector<std::string>& options)
{
    while (true)
    {
        std::cout << message;
        std::string input = DomainUtils::ToUpperUtf8(DomainUtils::Trim(ReadConsoleLine()));
        for (const std::string& option : options)
        {
            if (input == option)
            {
                std::cout << std::endl;
                return input;
            }
        }
        std::cout << "[LỖI] Lựa chọn không hợp lệ!" << std::endl;
    }
}

int ConsoleHelper::ChooseIndex(const std::string& message, int max)
{
    int index = 0;
    while (index < 1 || index > max)
    {
        std::cout << message;
        if (!DomainUtils::TryParseInt(ReadConsoleLine(), index) || index < 1 || index > max)
        {
            std::cout << "[LỖI] Số thứ tự không hợp lệ!" << std::endl;
            index = 0;
        }
    }
    std::cout << std::endl;
    return index;
}

std::vector<int> ConsoleHelper::InputIndexList(const std::string& message, int max)
{
    std::string text = InputNotEmpty(message, "[LỖI] Chưa nhập số thứ tự nào!");
    std::vector<int> result;
    for (const std::string& part : DomainUtils::Split(text, ','))
    {
        std::string trimmed = DomainUtils::Trim(part);
        int index = 0;
        if (DomainUtils::TryParseInt(trimmed, index) && index >= 1 && index <= max)
        {
            result.push_back(index);
        }
        else
        {
            std::cout << "[BỎ QUA] Số thứ tự không hợp lệ: " << trimmed << std::endl;
        }
    }
    return result;
}

void ConsoleHelper::PrintBookOverview(const Book& book)
{
    int idLen = DomainUtils::Utf8Length(book.GetID());
    int nameLen = DomainUtils::Utf8Length(book.GetName());
    int authorLen = DomainUtils::Utf8Length(book.GetAuthor());

    std::string idCol = std::string(static_cast<size_t>(std::max(0, 6 - idLen) / 2), ' ') + book.GetID();
    std::string nameCol = book.GetName() + std::string(static_cast<size_t>(std::max(0, 105 - nameLen)), '.');
    std::string authorCol = std::string(static_cast<size_t>(std::max(0, 25 - authorLen) / 2), ' ') + book.GetAuthor();

    std::cout << "| " << DomainUtils::PadRightUtf8(idCol, 6)
              << " | " << DomainUtils::PadRightUtf8(nameCol, 105)
              << " | " << DomainUtils::PadRightUtf8(authorCol, 25)
              << " | " << book.GetStatusMessage() << std::endl;
}

void ConsoleHelper::PrintBookDetails(const Book& book)
{
    for (const auto& kv : book.GetDetails())
    {
        std::cout << "[ " << kv.first << " ] : " << kv.second << std::endl;
    }
}

void ConsoleHelper::PrintPersonDetails(const Person& person)
{
    for (const auto& kv : person.GetDetails())
    {
        std::cout << "[ " << kv.first << " ] : " << kv.second << std::endl;
    }
}

void ConsoleHelper::PrintSlipDetails(const BorrowingSlip& slip)
{
    std::cout << "[ Mã phiếu ] : " << slip.GetID() << std::endl;
    std::cout << "[ Độc giả ] : " << slip.GetBorrower()->GetName() << " (" << slip.GetBorrower()->GetID() << ")" << std::endl;
    std::cout << "[ Trạng thái ] : " << slip.GetStatusMessage() << std::endl;
    if (slip.GetStatus() == SlipStatus::Borrowing || slip.GetStatus() == SlipStatus::Returned)
    {
        if (slip.GetApprover() != nullptr)
        {
            std::cout << "[ Thủ thư giao ] : " << slip.GetApprover()->GetName()
                      << " (" << slip.GetApprover()->GetID() << ")" << std::endl;
        }
        else
        {
            std::cout << "[ Thủ thư giao ] : (không còn trong hệ thống)" << std::endl;
        }
        std::cout << "[ Ngày mượn ] : " << slip.GetBorrowDate().ToString() << std::endl;
        std::cout << "[ Hạn trả ] : " << slip.GetDueDate().ToString() << std::endl;
    }
    if (slip.GetStatus() == SlipStatus::Returned)
    {
        std::cout << "[ Ngày trả ] : " << slip.GetReturnDate().ToString() << std::endl;
    }
    if (slip.GetTotalFine() > 0)
    {
        std::cout << "[ Tổng tiền phạt ] : " << DomainUtils::FormatNumber(slip.GetTotalFine()) << " VNĐ" << std::endl;
    }
    std::cout << "[ Danh sách sách ] :" << std::endl;
    for (const Book* book : slip.GetBorrowBooks())
    {
        std::cout << "   - " << book->GetID() << " | " << book->GetName() << " | " << book->GetAuthor() << std::endl;
    }
}

void ConsoleHelper::PrintBookList(const std::vector<Book*>& books)
{
    std::cout << std::endl;
    std::cout << std::string(175, '=') << std::endl;
    std::cout << std::endl;

    for (size_t i = 0; i < books.size(); i++)
    {
        if (DomainUtils::StartsWith(books[i]->GetID(), "TB"))
            ConsolePlatform::SetTextColor(ConsolePlatform::Color::Green);
        else if (DomainUtils::StartsWith(books[i]->GetID(), "TH"))
            ConsolePlatform::SetTextColor(ConsolePlatform::Color::Blue);
        else
            ConsolePlatform::SetTextColor(ConsolePlatform::Color::Yellow);

        std::string stt = "[" + std::to_string(i + 1) + "]";
        std::cout << DomainUtils::PadRightUtf8(stt, 6);
        PrintBookOverview(*books[i]);
        ConsolePlatform::ResetTextColor();
    }

    std::cout << std::endl;
    std::cout << std::string(175, '=') << std::endl;
}

void ConsoleHelper::PrintSlipList(const std::vector<std::shared_ptr<BorrowingSlip>>& slips)
{
    for (size_t i = 0; i < slips.size(); i++)
    {
        std::cout << std::endl;
        std::cout << "---------- Phiếu số [" << (i + 1) << "] ----------" << std::endl;
        PrintSlipDetails(*slips[i]);
    }
}
