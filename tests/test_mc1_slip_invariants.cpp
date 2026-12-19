// Phụ trách: TV1 (MC1 - Đối tượng luôn hợp lệ)

#include "TestFramework.h"
#include "TestSuites.h"

#include "domain/common/OperationResult.h"
#include "domain/common/StatusEnums.h"

#include <stdexcept>

namespace
{
    void TestOperationResultValueSemantics()
    {
        OperationResult okDefault = OperationResult::Ok();
        CHECK(okDefault.success);
        CHECK(okDefault.message.empty());

        OperationResult okMsg1 = OperationResult::Ok("Thành công");
        OperationResult okMsg2 = OperationResult::Ok("Thành công");
        OperationResult failMsg = OperationResult::Fail("Từ chối");

        CHECK(okMsg1 == okMsg2);
        CHECK(okMsg1 != okDefault);
        CHECK(okMsg1 != failMsg);
        CHECK(!failMsg.success);
        CHECK(failMsg.message == "Từ chối");
    }

    void TestStatusEnumsRoundtripAndInvalidRejections()
    {
        // BookStatus roundtrip
        CHECK(BookStatusToString(BookStatus::Available) == "Available");
        CHECK(BookStatusToString(BookStatus::Reserved) == "Reserved");
        CHECK(BookStatusToString(BookStatus::Borrowed) == "Borrowed");
        CHECK(BookStatusToString(BookStatus::Damaged) == "Damaged");
        CHECK(BookStatusToString(BookStatus::Lost) == "Lost");

        CHECK(ParseBookStatus("Available") == BookStatus::Available);
        CHECK(ParseBookStatus("Reserved") == BookStatus::Reserved);
        CHECK(ParseBookStatus("Borrowed") == BookStatus::Borrowed);
        CHECK(ParseBookStatus("Damaged") == BookStatus::Damaged);
        CHECK(ParseBookStatus("Lost") == BookStatus::Lost);

        CHECK_THROWS(std::invalid_argument, ParseBookStatus(""));
        CHECK_THROWS(std::invalid_argument, ParseBookStatus("available"));
        CHECK_THROWS(std::invalid_argument, ParseBookStatus("Unknown"));
        CHECK_THROWS(std::invalid_argument, BookStatusToString(static_cast<BookStatus>(99)));

        // RBClassify roundtrip
        CHECK(RBClassifyToString(RBClassify::Unique) == "Unique");
        CHECK(RBClassifyToString(RBClassify::Not_Unique) == "Not_Unique");
        CHECK(ParseRBClassify("Unique") == RBClassify::Unique);
        CHECK(ParseRBClassify("Not_Unique") == RBClassify::Not_Unique);

        CHECK_THROWS(std::invalid_argument, ParseRBClassify(""));
        CHECK_THROWS(std::invalid_argument, ParseRBClassify("unique"));
        CHECK_THROWS(std::invalid_argument, RBClassifyToString(static_cast<RBClassify>(42)));

        // SlipStatus roundtrip (5-state machine states)
        CHECK(SlipStatusToString(SlipStatus::Draft) == "Draft");
        CHECK(SlipStatusToString(SlipStatus::WaitingForPickup) == "WaitingForPickup");
        CHECK(SlipStatusToString(SlipStatus::Borrowing) == "Borrowing");
        CHECK(SlipStatusToString(SlipStatus::Returned) == "Returned");
        CHECK(SlipStatusToString(SlipStatus::Cancelled) == "Cancelled");

        CHECK(ParseSlipStatus("Draft") == SlipStatus::Draft);
        CHECK(ParseSlipStatus("WaitingForPickup") == SlipStatus::WaitingForPickup);
        CHECK(ParseSlipStatus("Borrowing") == SlipStatus::Borrowing);
        CHECK(ParseSlipStatus("Returned") == SlipStatus::Returned);
        CHECK(ParseSlipStatus("Cancelled") == SlipStatus::Cancelled);

        CHECK_THROWS(std::invalid_argument, ParseSlipStatus(""));
        CHECK_THROWS(std::invalid_argument, ParseSlipStatus("Expired"));
        CHECK_THROWS(std::invalid_argument, SlipStatusToString(static_cast<SlipStatus>(-1)));
    }
}

void TestEntityInvariantsMC1_Slip()
{
    TestOperationResultValueSemantics();
    TestStatusEnumsRoundtripAndInvalidRejections();

    // Lưu ý (Đợt 3 theo README): sau khi các nhánh nền móng Đợt 1-2 (DomainUtils, DateTime,
    // FakeClock, Book, Reader, Librarian, Library, BorrowingSlipCart) đã merge vào main,
    // bổ sung thêm kịch bản kiểm thử tích hợp BorrowingSlip (5 trạng thái, optional dates,
    // SameAs) và LibraryGuards (ChangeBookStatus 2 chiều, CollectPenalty âm/vượt nợ) tại đây.
}
