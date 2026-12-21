// Giao diện web (tùy chọn): kênh thông báo YC3 cho trình duyệt.

#include "web/WebNotifier.h"

void WebNotifier::OnEvent(const LibraryEvent& event) {
    const std::size_t maxEvents = 200;
    this->events.emplace_back(++this->lastNumber, event);
    if (this->events.size() > maxEvents) this->events.pop_front();
}
