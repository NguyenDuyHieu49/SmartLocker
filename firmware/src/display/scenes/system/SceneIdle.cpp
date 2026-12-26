#include "SceneIdle.h"
#include "SystemConfig.h"
#include "../../../devices/DeviceManager.h"
#include "../../SceneManager.h"

SceneIdle::SceneIdle() 
    : _deviceManager(nullptr),
      _sceneManager(nullptr),
      _lastTickTime(0) {}

void SceneIdle::init(DeviceManager* deviceManager, SceneManager* sceneManager) {
    _deviceManager = deviceManager;
    _sceneManager = sceneManager;
}

void SceneIdle::enter() {
    Serial.println(F("\n=============================================="));
    Serial.println(F("[UI] Đang hiện màn hình Chờ (SceneIdle)"));
    Serial.println(F("==============================================\n"));
    resetIdleTimer();

    // Giảm độ sáng đèn nền khi vào chế độ chờ (tiết kiệm điện)
    if (_deviceManager) {
        _deviceManager->getTftDriver().setBrightness(TFT_BRIGHTNESS_IDLE);
    }

    // Hiển thị giao diện màn hình chờ đồ họa lên TFT
    if (_deviceManager) {
        String timeStr = "00:00:00";
        String dateStr = "2026-10-17";
        if (_deviceManager->getRtcDriver().isRunning()) {
            String fullDt = _deviceManager->getRtcDriver().getFormattedDateTime();
            if (fullDt.length() >= 19) {
                dateStr = fullDt.substring(0, 10);
                timeStr = fullDt.substring(11, 19);
            }
        }
        _deviceManager->getTftDriver().renderIdleScreen(timeStr, dateStr, "SmartBox");
    }
}

void SceneIdle::resetIdleTimer() {
    _lastTickTime = 0;
}

void SceneIdle::update() {
    unsigned long now = millis();

    // 1. Kiểm tra phím bấm từ bàn phím ma trận 4x4 -> Chuyển về Menu
    if (_deviceManager) {
        KeypadDriver& keypad = _deviceManager->getKeypadDriver();
        if (keypad.hasKey()) {
            char key = keypad.getKey();
            resetIdleTimer();
            Serial.printf("[IDLE] Đã bấm phím '%c' -> Chuyển về màn hình Menu.\n", key);
            if (_sceneManager) {
                _sceneManager->switchTo(SceneId::MAIN_MENU);
            }
            return;
        }
    }

    // 2. Cập nhật đồng hồ trên màn hình TFT và log thời gian ra Serial ngay lập tức mỗi giây (1000ms)
    if (now - _lastTickTime >= 1000UL) {
        _lastTickTime = now;
        String timeOnly = "00:00:00";
        String fullDt = "";

        if (_deviceManager && _deviceManager->getRtcDriver().isRunning()) {
            fullDt = _deviceManager->getRtcDriver().getFormattedDateTime();
            if (fullDt.length() >= 19) {
                timeOnly = fullDt.substring(11, 19);
            } else {
                timeOnly = fullDt;
            }
        } else {
            uint32_t sec = now / 1000;
            char buf[32];
            snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", (unsigned long)(sec / 3600), (unsigned long)((sec % 3600) / 60), (unsigned long)(sec % 60));
            timeOnly = String(buf);
            fullDt = String("Uptime ") + timeOnly;
        }

        // Cập nhật mặt đồng hồ TFT
        if (_deviceManager) {
            _deviceManager->getTftDriver().updateIdleClock(timeOnly);
        }

        // Đếm giây hiển thị ra Serial ngay lập tức (không cần chờ 60s)
        Serial.printf("[IDLE] Thời gian hiện tại: %s\n", fullDt.c_str());
    }
}

void SceneIdle::exit() {
    // Khôi phục lại độ sáng 100% khi người dùng tương tác hoặc rời khỏi màn hình chờ
    if (_deviceManager) {
        _deviceManager->getTftDriver().setBrightness(TFT_BRIGHTNESS_ACTIVE);
    }
}
