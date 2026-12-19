#include "infrastructure/ConsoleNotifier.h"
#include "domain/common/DomainUtils.h"

#include <iostream>

void ConsoleNotifier::OnEvent(const LibraryEvent& event)
{
    std::cout << "[THÔNG BÁO][" << ToString(event.GetType()) << "] "
              << "Ngày: " << event.GetDate().ToString()
              << " | Độc giả: " << event.GetRecipientId()
              << " | Tham chiếu: " << event.GetReferenceId();

    if (event.GetAmount() > 0)
    {
        std::cout << " | Số tiền: " << DomainUtils::FormatNumber(event.GetAmount()) << " VNĐ";
    }

    std::cout << std::endl;
}
