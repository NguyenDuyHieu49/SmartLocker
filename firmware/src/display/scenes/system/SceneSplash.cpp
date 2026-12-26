#include "SceneSplash.h"
#include "../../../devices/TftDriver.h"

TftDriver* SceneSplash::_tftDriver = nullptr;

SceneSplash::SceneSplash() {}

void SceneSplash::initTft(TftDriver* tftDriver) {
    _tftDriver = tftDriver;
}

void SceneSplash::enter() {
    Serial.println(F("\n=============================================="));
    Serial.println(F("       SMARTBOX - KHỞI ĐỘNG HỆ THỐNG          "));
    Serial.println(F("=============================================="));

    if (_tftDriver) {
        _tftDriver->renderBootScreen(0, "Khoi tao he thong...");
    }
}

void SceneSplash::update() {}

void SceneSplash::exit() {}

void SceneSplash::printProgress(int percent, const char* statusMsg) {
    percent = constrain(percent, 0, 100);
    const int barWidth = 20;
    int filled = (percent * barWidth) / 100;
    Serial.print(F("[BOOT] ["));
    for (int i = 0; i < barWidth; ++i) {
        if (i < filled) {
            Serial.print("\xE2\x96\x88"); // █
        } else {
            Serial.print("\xE2\x96\x91"); // ░
        }
    }
    Serial.printf("] %3d%%\n", percent);

    if (_tftDriver) {
        _tftDriver->renderBootScreen(percent, statusMsg);
    }
}
