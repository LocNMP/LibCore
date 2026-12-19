#ifndef DOMAIN_EVENTS_INOTIFICATION_LISTENER_H
#define DOMAIN_EVENTS_INOTIFICATION_LISTENER_H

// Phụ trách: TV6 (YC3 - Thông báo sự kiện nghiệp vụ)

#include "domain/events/LibraryEvent.h"

// Kênh nhận thông báo do Domain Core khai báo (Observer + Dependency Inversion).
// Cài đặt: ConsoleNotifier (Infrastructure) và FakeNotifier (tests).
// Library chỉ giữ con trỏ quan sát: listener phải sống lâu hơn Library hoặc tự gỡ đăng ký trước khi bị hủy.
class INotificationListener
{
public:
    virtual void OnEvent(const LibraryEvent& event) = 0;
    virtual ~INotificationListener() = default;
};

#endif
