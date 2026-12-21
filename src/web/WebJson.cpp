// Giao diện web (tùy chọn): đổi đối tượng Domain thành JSON.

#include "web/WebJson.h"
#include "web/Json.h"

namespace WebJson {
    std::string FromDetails(const std::vector<std::pair<std::string, std::string>>& details) {
        Json::Array rows;
        for (const auto& [label, value] : details) {
            rows.Raw(Json::Object().Text("label", label).Text("value", value).Str());
        }
        return rows.Str();
    }

    std::string FromBook(const Book& book) {
        return Json::Object()
            .Text("id", book.GetID())
            .Text("name", book.GetName())
            .Text("author", book.GetAuthor())
            .Text("location", book.GetLocation())
            .Text("status", BookStatusToString(book.GetStatus()))
            .Text("statusText", book.GetStatusMessage())
            .Str();
    }

    std::string FromReader(const Reader& reader) {
        return Json::Object()
            .Text("id", reader.GetID())
            .Text("name", reader.GetName())
            .Text("phone", reader.GetPhoneNumber())
            .Number("borrowed", reader.GetCurrBorrowAmount())
            .Number("maxBorrow", reader.GetMaxBorrowAmount())
            .Number("debt", reader.GetTotalDebt())
            .Str();
    }

    std::string FromSlip(const BorrowingSlip& slip) {
        const SlipStatus status = slip.GetStatus();
        const bool handedOver = status == SlipStatus::Borrowing || status == SlipStatus::Returned;
        const Librarian* approver = slip.GetApprover();

        Json::Array books;
        for (const Book* book : slip.GetBorrowBooks()) books.Raw(FromBook(*book));

        return Json::Object()
            .Text("id", slip.GetID())
            .Text("status", SlipStatusToString(status))
            .Text("statusText", slip.GetStatusMessage())
            .Text("readerId", slip.GetBorrower()->GetID())
            .Text("readerName", slip.GetBorrower()->GetName())
            .Text("approver", approver == nullptr ? "" : approver->GetName())
            .Text("borrowDate", handedOver ? slip.GetBorrowDate().ToString() : "")
            .Text("dueDate", handedOver ? slip.GetDueDate().ToString() : "")
            .Text("returnDate", status == SlipStatus::Returned ? slip.GetReturnDate().ToString() : "")
            .Number("fine", slip.GetTotalFine())
            .Raw("books", books.Str())
            .Str();
    }

    std::string FromEvent(long long number, const LibraryEvent& event) {
        return Json::Object()
            .Number("number", number)
            .Text("type", ToString(event.GetType()))
            .Text("date", event.GetDate().ToString())
            .Text("readerId", event.GetRecipientId())
            .Text("reference", event.GetReferenceId())
            .Number("amount", event.GetAmount())
            .Str();
    }
}
