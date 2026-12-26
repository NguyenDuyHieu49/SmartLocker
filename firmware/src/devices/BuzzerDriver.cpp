#include "BuzzerDriver.h"
#include "PinConfig.h"

BuzzerDriver::BuzzerDriver() 
    : _isInitialized(false), _isAlarming(false), _isBeeping(false), _beepEndTime(0), _lastAlarmToggle(0), _alarmPinState(false) {}

void BuzzerDriver::init() {
    if (_isInitialized) return;
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);
    _isInitialized = true;
    Serial.printf("[Buzzer] Khởi tạo còi báo tại GPIO %d thành công!\n", PIN_BUZZER);
}

void BuzzerDriver::update() {
    uint32_t now = millis();

    // 1. Xử lý tiếng bíp ngắn (Non-blocking)
    if (_isBeeping && now >= _beepEndTime) {
        digitalWrite(PIN_BUZZER, LOW);
        _isBeeping = false;
    }

    // 2. Xử lý hú còi cảnh báo ngắt quãng (chu kỳ 300ms bật / 300ms tắt)
    if (_isAlarming) {
        if (now - _lastAlarmToggle >= 300) {
            _lastAlarmToggle = now;
            _alarmPinState = !_alarmPinState;
            digitalWrite(PIN_BUZZER, _alarmPinState ? HIGH : LOW);
        }
    }
}

void BuzzerDriver::beep(uint16_t durationMs) {
    digitalWrite(PIN_BUZZER, HIGH);
    _isBeeping = true;
    _beepEndTime = millis() + durationMs;
}

void BuzzerDriver::startAlarm() {
    if (!_isAlarming) {
        Serial.println(F("[Buzzer] BẬT CÒI BÁO ĐỘNG (Quên đóng cửa quá lâu)!"));
        _isAlarming = true;
        _alarmPinState = true;
        _lastAlarmToggle = millis();
        digitalWrite(PIN_BUZZER, HIGH);
    }
}

void BuzzerDriver::stop() {
    if (_isAlarming || _isBeeping) {
        Serial.println(F("[Buzzer] Tắt còi báo."));
        _isAlarming = false;
        _isBeeping = false;
        digitalWrite(PIN_BUZZER, LOW);
    }
}

bool BuzzerDriver::isAlarming() const {
    return _isAlarming;
}

void BuzzerDriver::alertDisplayError() {
    init(); // Đảm bảo GPIO đã được thiết lập OUTPUT
    Serial.println(F("[Buzzer] BÁO ĐỘNG: LỖI KHỞI TẠO MÀN HÌNH (Display Init Failed)!"));
    // Phát 3 tiếng bíp dài báo lỗi phần cứng màn hình
    for (int i = 0; i < 3; i++) {
        digitalWrite(PIN_BUZZER, HIGH);
        delay(300);
        digitalWrite(PIN_BUZZER, LOW);
        if (i < 2) delay(150);
    }
}

void BuzzerDriver::playSuccessMelody() {
    init();
    Serial.println(F("[Buzzer] Giai điệu thành công (4 nốt vui tai)..."));
    // Giai điệu tươi vui 4 nốt: C6 (1046Hz), E6 (1318Hz), G6 (1568Hz), C7 (2093Hz)
    const uint16_t notes[] = { 1046, 1318, 1568, 2093 };
    const uint16_t durations[] = { 80, 80, 80, 160 };

    for (int i = 0; i < 4; i++) {
        tone(PIN_BUZZER, notes[i], durations[i]);
        delay(durations[i] + 35);
    }
    noTone(PIN_BUZZER);
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);
}
