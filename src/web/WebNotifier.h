#ifndef WEB_WEB_NOTIFIER_H
#define WEB_WEB_NOTIFIER_H

// Giao diện web (tùy chọn): thêm một kênh thông báo cho YC3 mà không sửa Library.

#include "domain/events/INotificationListener.h"

#include <deque>
#include <utility>

// Giữ các sự kiện gần nhất trong RAM để trình duyệt hỏi lấy. Mỗi sự kiện có số thứ tự tăng dần.
class WebNotifier : public INotificationListener {
private:
    std::deque<std::pair<long long, LibraryEvent>> events;
    long long lastNumber = 0;

public:
    void OnEvent(const LibraryEvent& event) override;

    const std::deque<std::pair<long long, LibraryEvent>>& GetEvents() const { return this->events; }
    long long GetLastNumber() const { return this->lastNumber; }
};

#endif
