#pragma once
#include <Arduino.h>
#include "SystemConfig.h"

class LimitSwitchDriver {
public:
    LimitSwitchDriver();
    void init();
    void update();
    
    bool isClosed(uint8_t index) const;
    bool isOpened(uint8_t index) const;
    bool hasChanged(uint8_t index); // Trả về true nếu trạng thái vừa thay đổi

    // Chỉ có tác dụng khi DOOR_SENSORS_ENABLED = false
    void assumeOpened(uint8_t index);
    void assumeClosed(uint8_t index);

private:
    bool _isClosed[TOTAL_BOXES];
    bool _lastReading[TOTAL_BOXES];
    bool _stateChanged[TOTAL_BOXES];
    uint32_t _lastDebounceTime[TOTAL_BOXES];
    uint32_t _assumedOpenAt[TOTAL_BOXES];

    void setAssumedState(uint8_t index, bool closed);
};
