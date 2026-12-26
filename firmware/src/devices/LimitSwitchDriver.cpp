#include "LimitSwitchDriver.h"
#include "PinConfig.h"
#include "SystemConfig.h"

namespace {

// Đo chân với điện trở kéo lên rồi kéo xuống để biết dây công tắc đang nối về đâu
void logPinWiring(const char* name, int pin) {
    pinMode(pin, INPUT_PULLUP);
    delay(2);
    const int up = digitalRead(pin);
    pinMode(pin, INPUT_PULLDOWN);
    delay(2);
    const int down = digitalRead(pin);
    pinMode(pin, INPUT_PULLUP);
    delay(2);
    const char* verdict = (up == HIGH && down == LOW) ? "HỞ (không nối đi đâu)"
                        : (up == LOW && down == LOW)  ? "nối GND"
                        : (up == HIGH && down == HIGH) ? "nối 3V3"
                                                       : "không ổn định";
    Serial.printf("[Switch] Đo dây %s (GPIO %2d): %s\n", name, pin, verdict);
}

}  // namespace

LimitSwitchDriver::LimitSwitchDriver() {
    for (uint8_t i = 0; i < TOTAL_BOXES; i++) {
        _isClosed[i] = !DOOR_SENSORS_ENABLED;
        _lastReading[i] = HIGH;
        _stateChanged[i] = false;
        _lastDebounceTime[i] = 0;
        _assumedOpenAt[i] = 0;
    }
}

void LimitSwitchDriver::init() {
    if (!DOOR_SENSORS_ENABLED) {
        Serial.println(F("[Switch] CHẾ ĐỘ KHÔNG CẢM BIẾN: trạng thái cửa là suy đoán, không đo thật."));
        return;
    }
    Serial.println(F("[Switch] Khởi tạo 5 công tắc hành trình cửa (INPUT_PULLUP):"));
    for (uint8_t i = 0; i < TOTAL_BOXES; i++) {
        char name[12];
        snprintf(name, sizeof(name), "ngăn %u", (unsigned)(i + 1));
        logPinWiring(name, LIMIT_SWITCH_PINS[i]);
    }
    for (uint8_t i = 0; i < TOTAL_BOXES; i++) {
        pinMode(LIMIT_SWITCH_PINS[i], INPUT_PULLUP);
        // Đọc trạng thái ban đầu, mức "Đóng" theo SWITCH_CLOSED_LEVEL
        bool reading = digitalRead(LIMIT_SWITCH_PINS[i]);
        _lastReading[i] = reading;
        _isClosed[i] = (reading == SWITCH_CLOSED_LEVEL);
        _stateChanged[i] = false;
        _lastDebounceTime[i] = 0;
        
        Serial.printf("  - Ngăn %d (GPIO %2d): %s\n", 
                      i + 1, LIMIT_SWITCH_PINS[i], 
                      _isClosed[i] ? "ĐANG ĐÓNG" : "ĐANG MỞ");
    }
}

void LimitSwitchDriver::update() {
    uint32_t now = millis();
    if (!DOOR_SENSORS_ENABLED) {
        for (uint8_t i = 0; i < TOTAL_BOXES; i++) {
            if (!_isClosed[i] && (now - _assumedOpenAt[i]) >= DOOR_ASSUME_CLOSED_MS) {
                setAssumedState(i, true);
            }
        }
        return;
    }
    for (uint8_t i = 0; i < TOTAL_BOXES; i++) {
        bool reading = digitalRead(LIMIT_SWITCH_PINS[i]);
        
        if (reading != _lastReading[i]) {
            _lastDebounceTime[i] = now;
            _lastReading[i] = reading;
        }

        if ((now - _lastDebounceTime[i]) >= SWITCH_DEBOUNCE_MS) {
            bool currentClosedState = (reading == SWITCH_CLOSED_LEVEL);
            if (currentClosedState != _isClosed[i]) {
                _isClosed[i] = currentClosedState;
                _stateChanged[i] = true;
                Serial.printf("[Switch] Ngăn %d thay đổi trạng thái: %s\n", 
                              i + 1, _isClosed[i] ? "ĐÃ ĐÓNG CỬA" : "ĐÃ MỞ CỬA");
            }
        }
    }
}

void LimitSwitchDriver::setAssumedState(uint8_t index, bool closed) {
    if (_isClosed[index] == closed) return;
    _isClosed[index] = closed;
    _stateChanged[index] = true;
    Serial.printf("[Switch] Ngăn %d (suy đoán): %s\n", index + 1, closed ? "ĐÃ ĐÓNG" : "ĐANG MỞ");
}

void LimitSwitchDriver::assumeOpened(uint8_t index) {
    if (DOOR_SENSORS_ENABLED || index >= TOTAL_BOXES) return;
    _assumedOpenAt[index] = millis();
    setAssumedState(index, false);
}

void LimitSwitchDriver::assumeClosed(uint8_t index) {
    if (DOOR_SENSORS_ENABLED || index >= TOTAL_BOXES) return;
    setAssumedState(index, true);
}

bool LimitSwitchDriver::isClosed(uint8_t index) const {
    if (index >= TOTAL_BOXES) return false;
    return _isClosed[index];
}

bool LimitSwitchDriver::isOpened(uint8_t index) const {
    return !isClosed(index);
}

bool LimitSwitchDriver::hasChanged(uint8_t index) {
    if (index >= TOTAL_BOXES) return false;
    bool changed = _stateChanged[index];
    _stateChanged[index] = false; // Reset sau khi đọc
    return changed;
}
