
// Phụ trách: TV2


// TODO(TV2): viết tay class FakeStorage : public IStorage
//   - Lưu dữ liệu trong RAM (ví dụ các vector<string> dạng CSV), KHÔNG đọc/ghi file.
//   - Save(lib) chụp lại trạng thái, Load(lib) dựng lại đối tượng qua constructor đầy đủ của Domain.



#ifndef TESTS_FAKES_FAKE_STORAGE_H
#define TESTS_FAKES_FAKE_STORAGE_H



#include "domain/ports/IStorage.h"

#include "domain/Library.h"
#include "domain/books/ReferenceBook.h"
#include "domain/books/Textbook.h"
#include "domain/books/Thesis.h"
#include "domain/common/DomainUtils.h"
#include "domain/people/Lecturer.h"
#include "domain/people/Librarian.h"
#include "domain/people/Student.h"
#include "domain/time/Shift.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

// Hand-written in-memory FakeStorage implementing IStorage (zero disk I/O).
class FakeStorage : public IStorage
{
private:
    std::vector<std::string> bookCsv;
    std::vector<std::string> readerCsv;
    std::vector<std::string> librarianCsv;
    std::vector<std::string> slipCsv;
    int saveCount = 0;

public:
    int GetSaveCount() const { return saveCount; }
    const std::vector<std::string>& GetSavedSlips() const { return slipCsv; }

    void Save(const Library& lib) override
    {
        bookCsv.clear();
        readerCsv.clear();
        librarianCsv.clear();
        slipCsv.clear();

        for (const Book* b : lib.GetBookStorage()) bookCsv.push_back(b->ToCSV());
        for (const Reader* r : lib.GetList_of_Reader()) readerCsv.push_back(r->ToCSV());
        for (const Librarian* l : lib.GetList_of_Librarian()) librarianCsv.push_back(l->ToCSV());
        for (const auto& s : lib.GetList_of_BorrowingSlip()) slipCsv.push_back(s->ToCSV());
        saveCount++;
    }

    void Load(Library& lib) override
    {
        DateOnly today = lib.GetClock().Today();

        for (const std::string& line : bookCsv)
        {
            auto data = DomainUtils::Split(line, ';');
            std::string id = data[0];
            DateOnly pub = DateOnly::ParseExact(DomainUtils::RemoveQuote(data[3]));
            BookStatus st = ParseBookStatus(data[5]);
            if (DomainUtils::StartsWith(id, "TB"))
                lib.AddBook(std::make_unique<Textbook>(id, data[1], data[2], pub, today, data[4], st, data[6]));
            else if (DomainUtils::StartsWith(id, "RB"))
                lib.AddBook(std::make_unique<ReferenceBook>(id, data[1], data[2], pub, today, data[4], st, data[6], ParseRBClassify(data[7])));
            else if (DomainUtils::StartsWith(id, "TH"))
                lib.AddBook(std::make_unique<Thesis>(id, data[1], data[2], pub, today, data[4], st, data[6], data[7], data[8]));
        }

        for (const std::string& line : readerCsv)
        {
            auto data = DomainUtils::Split(line, ';');
            long long debt = std::stoll(data[3]);
            if (DomainUtils::StartsWith(data[0], "ST"))
                lib.AddReader(std::make_unique<Student>(data[0], data[1], data[2], debt, data[4]));
            else if (DomainUtils::StartsWith(data[0], "LT"))
                lib.AddReader(std::make_unique<Lecturer>(data[0], data[1], data[2], debt, data[4]));
        }

        for (const std::string& line : librarianCsv)
        {
            auto data = DomainUtils::Split(line, ';');
            Shift shift(TimeOnly::Parse(data[3]), TimeOnly::Parse(data[4]));
            lib.AddLibrarian(std::make_unique<Librarian>(data[0], data[1], data[2], shift));
        }

        for (const std::string& line : slipCsv)
        {
            auto data = DomainUtils::Split(line, ';');
            Reader* borrower = lib.FindReader(data[1]);
            Librarian* approver = data[2].empty() ? nullptr : lib.FindLibrarian(data[2]);
            SlipStatus status = ParseSlipStatus(data[3]);
            std::optional<DateOnly> bDate, dDate, rDate;
            if (!DomainUtils::RemoveQuote(data[4]).empty()) bDate = DateOnly::ParseExact(DomainUtils::RemoveQuote(data[4]));
            if (!DomainUtils::RemoveQuote(data[5]).empty()) dDate = DateOnly::ParseExact(DomainUtils::RemoveQuote(data[5]));
            if (!DomainUtils::RemoveQuote(data[6]).empty()) rDate = DateOnly::ParseExact(DomainUtils::RemoveQuote(data[6]));
            long long fine = std::stoll(data[7]);
            std::vector<Book*> books;
            if (data.size() > 8 && !data[8].empty())
            {
                for (const std::string& bid : DomainUtils::Split(data[8], ','))
                    if (Book* b = lib.FindBook(bid)) books.push_back(b);
            }
            auto slip = std::make_shared<BorrowingSlip>(data[0], borrower, approver, status, bDate, dDate, rDate, fine, books);
            if (status == SlipStatus::Borrowing || status == SlipStatus::WaitingForPickup)
                borrower->IncreaseBorrowAmount(static_cast<int>(books.size()));
            lib.AddSlip(std::move(slip));
        }
    }
};

#endif
