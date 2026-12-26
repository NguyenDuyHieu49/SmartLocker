#pragma once
#include <Arduino.h>

class BuzzerDriver {
public:
    BuzzerDriver();
    void init();
    void update();
    
    void beep(uint16_t durationMs = 80);
    void startAlarm(); // Hú còi ngắt quãng khi quên đóng cửa quá lâu
    void stop();
    bool isAlarming() const;
    void alertDisplayError();
    void playSuccessMelody();

private:
    bool _isInitialized;
    bool _isAlarming;
    bool _isBeeping;
    uint32_t _beepEndTime;
    uint32_t _lastAlarmToggle;
    bool _alarmPinState;
};
