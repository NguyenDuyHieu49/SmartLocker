#pragma once
#include <Arduino.h>

class BoxController {
public:
    BoxController();
    void init();
    void update();
    void requestOpen(uint8_t boxIndex);
    void requestLock(uint8_t boxIndex);
};
