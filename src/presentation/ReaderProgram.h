#ifndef PRESENTATION_READER_PROGRAM_H
#define PRESENTATION_READER_PROGRAM_H

// Phụ trách: TV3

#include "domain/Library.h"

#include <memory>
#include <string>
#include <vector>

// Presentation controller for the Reader console session (UI only, no business rules).
// Phím tắt: F/A/R/V/S/C/H/M/E.
class ReaderProgram
{
private:
    Reader* user;
    Library& library;
    std::shared_ptr<BorrowingSlip> bookBox;
    std::vector<Book*> searchResult;

    void DetailView(const std::vector<Book*>& books);
    void DisplayBookBoxStatus() const;
    void DisplayBookBox();
    void SearchBook();
    void ShowHistory(const std::string& request) const;
    void DisplayGuideMenu() const;
    void AddBookToSlip();
    void RemoveBookFromSlip();
    void SaveSlip();
    bool ExitSession();
    void SortBookByNameLength();

public:
    ReaderProgram(Reader* reader, Library& lib);
    void ClearBookBox();
    void Run();
};

#endif
