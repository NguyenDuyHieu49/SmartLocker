#pragma once
#include <Arduino.h>
#include <functional>
#include "PcaServoDriver.h"
#include "LimitSwitchDriver.h"
#include "KeypadDriver.h"
#include "RtcDriver.h"
#include "BuzzerDriver.h"
#include "TftDriver.h"

class DeviceManager {
public:
    DeviceManager();
    void initBuzzer();
    bool initDisplay(bool verbose = true);
    bool initDevices(bool verbose = true, std::function<void(int percent)> onProgress = nullptr);
    void updateDevices();
    void alertDisplayError();

    PcaServoDriver& getServoDriver();
    LimitSwitchDriver& getLimitSwitchDriver();
    KeypadDriver& getKeypadDriver();
    RtcDriver& getRtcDriver();
    BuzzerDriver& getBuzzerDriver();
    TftDriver& getTftDriver();

private:
    PcaServoDriver _servoDriver;
    LimitSwitchDriver _limitSwitchDriver;
    KeypadDriver _keypadDriver;
    RtcDriver _rtcDriver;
    BuzzerDriver _buzzerDriver;
    TftDriver _tftDriver;
};
