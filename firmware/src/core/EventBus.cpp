#include "EventBus.h"

EventBus::EventBus() {
    // pseudo
}

EventBus& EventBus::instance() {
    static EventBus s_instance;
    return s_instance;
}

void EventBus::subscribe() {
    // pseudo: lắng nghe sự kiện
}

void EventBus::publish() {
    // pseudo: phát sự kiện
}
