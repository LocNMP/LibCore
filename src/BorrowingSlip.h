#ifndef BORROWINGSLIP_H
#define BORROWINGSLIP_H

#include "ICanIO.h"
#include "IToCSV.h"
#include "IIdentifiable.h"
#include "Status_Enums.h"
#include "CommonUtils.h"

#include <memory>
#include <string>
#include <vector>

class Book;
class Reader;
class Librarian;
class Library;

class BorrowingSlip : public ICanOutput, public IToCSV, public IIdentifiable,
                      public std::enable_shared_from_this<BorrowingSlip>
{
private:
    std::string sID = "[DRAFT]";
    Reader* rBorrower = nullptr;
    Librarian* rApprover = nullptr;
    DateOnly rBorrowDate;
    DateOnly rDueDate;
    DateOnly rReturnDate;
    std::vector<Book*> lBorrowBooks;
    SlipStatus eStatus;
    long long lTotalFine = 0;

    static const long long DamageFine = 100000;
    static const long long LostFine = 200000;

    void SetIDPrivate(const std::string& value);
    void SetBorrower(Reader* value);
    void SetApprover(Librarian* value);
    void SetStatus(SlipStatus value);
    void SetTotalFine(long long value);
    std::string StatusMessage() const;

public:
    BorrowingSlip(Reader* borrower);
    BorrowingSlip(const std::string& id, Reader* borrower, Librarian* approver,
                  SlipStatus status, const DateOnly& borrowDate,
                  const DateOnly& dueDate, const DateOnly& returnDate,
                  long long totalFine, const std::vector<Book*>& books);

    std::string GetID() const override { return this->sID; }
    Reader* GetBorrower() const { return this->rBorrower; }
    Librarian* GetApprover() const { return this->rApprover; }
    DateOnly GetBorrowDate() const;
    DateOnly GetDueDate() const;
    DateOnly GetReturnDate() const;
    const std::vector<Book*>& GetBorrowBooks() const { return this->lBorrowBooks; }
    SlipStatus GetStatus() const { return this->eStatus; }
    long long GetTotalFine() const { return this->lTotalFine; }

    void SetID(const std::string& id);
    void SentToDataBase(Library& Lib, SlipStatus initStatus);
    void CompleteHandover(Librarian* Approver);
    void ProcessReturn(int DamageNumber, int LostNumber);
    void ReaderReset();
    void LibrarianCancel();

    void Output() const override;
    std::string ToCSV() const override;

    BorrowingSlip& operator+=(Book* book);
    BorrowingSlip& operator-=(int book_index);
    friend BorrowingSlip& operator+(BorrowingSlip& slip, Book* book);
    friend BorrowingSlip& operator-(BorrowingSlip& slip, int book_index);
};

#endif
