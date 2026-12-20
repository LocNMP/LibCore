#ifndef TESTS_FAKES_FAKE_NOTIFIER_H
#define TESTS_FAKES_FAKE_NOTIFIER_H

// Phụ trách: TV6 (YC3 - Thông báo sự kiện nghiệp vụ)

#include "domain/events/INotificationListener.h"

#include <cstddef>
#include <vector>

// Kênh thông báo giả cho test: ghi lại mọi LibraryEvent trong RAM, KHÔNG in ra console.
class FakeNotifier : public INotificationListener
{
private:
    std::vector<LibraryEvent> events;

public:
    void OnEvent(const LibraryEvent& event) override { this->events.push_back(event); }

    const std::vector<LibraryEvent>& GetEvents() const { return this->events; }
    std::size_t Count() const { return this->events.size(); }
    const LibraryEvent& Last() const { return this->events.back(); }

    std::size_t CountOf(LibraryEventType type) const
    {
        std::size_t n = 0;
        for (const LibraryEvent& e : this->events)
        {
            if (e.GetType() == type) ++n;
        }
        return n;
    }

    void Clear() { this->events.clear(); }
};

#endif
