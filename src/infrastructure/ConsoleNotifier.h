#ifndef INFRASTRUCTURE_CONSOLE_NOTIFIER_H
#define INFRASTRUCTURE_CONSOLE_NOTIFIER_H

// Phụ trách: TV6 (YC3 - Thông báo sự kiện nghiệp vụ)

#include "domain/events/INotificationListener.h"

// Kênh thông báo thật: in sự kiện ra console (được phép dùng std::cout vì ở tầng Infrastructure).
class ConsoleNotifier : public INotificationListener
{
public:
    void OnEvent(const LibraryEvent& event) override;
};

#endif
