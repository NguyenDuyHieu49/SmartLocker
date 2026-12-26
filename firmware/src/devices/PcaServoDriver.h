#pragma once
#include <Arduino.h>
#include <Adafruit_PWMServoDriver.h>

class PcaServoDriver {
public:
    PcaServoDriver();
    bool init(bool verbose = true);
    void setAngle(uint8_t channel, int angle, bool verbose = true);
    void lock(uint8_t channel, bool verbose = true);
    void unlock(uint8_t channel);
    bool isReady() const;

private:
    Adafruit_PWMServoDriver _pca;
    bool _isReady;
    uint16_t angleToPulse(int angle);
};
