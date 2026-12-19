#ifndef PRESENTATION_LIBRARIAN_PROGRAM_H
#define PRESENTATION_LIBRARIAN_PROGRAM_H

// Phụ trách: TV6

#include "domain/Library.h"

#include <memory>

// Presentation controller for the Librarian console session (UI only; business rules live in Domain).
class LibrarianProgram
{
private:
    Librarian* user;
    Library& library;

    void HandOverBookAtCounter();
    void ProcessBookReturn();
    void CollectBookPenalty();
    void ReaderService();
    void BookService();
    void CreateCounterSlip();
    void ExportReport();            // YC2: chọn Plain Text / CSV / Markdown, gọi ReportExporter (TV5)
    void DisplayGuideMenu() const;

    std::unique_ptr<Reader> PromptCreateReader() const;
    std::unique_ptr<Book> PromptCreateBook() const;

public:
    LibrarianProgram(Librarian* librarian, Library& lib);
    void Run();
};

#endif
