#pragma once
#include <Arduino.h>

class EventBus {
public:
    static EventBus& instance();
    void subscribe();
    void publish();

private:
    EventBus();
};
