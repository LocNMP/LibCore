#ifndef PRESENTATION_CONSOLE_HELPER_H
#define PRESENTATION_CONSOLE_HELPER_H

// Phụ trách: TV6

#include "domain/books/Book.h"
#include "domain/borrowing/BorrowingSlip.h"
#include "domain/people/Person.h"

#include <memory>
#include <string>
#include <vector>

class ConsoleHelper
{
public:
    static std::string ReadConsoleLine();
    static std::string InputLine(const std::string& message);
    static std::string InputNotEmpty(const std::string& message, const std::string& errorMessage);
    static std::string ChooseOption(const std::string& message, const std::vector<std::string>& options);
    static int ChooseIndex(const std::string& message, int max);
    static std::vector<int> InputIndexList(const std::string& message, int max);

    static void PrintBookOverview(const Book& book);
    static void PrintBookDetails(const Book& book);
    static void PrintPersonDetails(const Person& person);
    static void PrintSlipDetails(const BorrowingSlip& slip);

    static void PrintBookList(const std::vector<Book*>& books);
    static void PrintSlipList(const std::vector<std::shared_ptr<BorrowingSlip>>& slips);
};

#endif
