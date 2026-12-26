#include "DeviceManager.h"
#include "PinConfig.h"
#include <Wire.h>

namespace {

// Nếu ESP32 bị reset giữa lúc đang đọc I2C, thiết bị có thể giữ SDA ở mức LOW mãi
// (reset ESP32 không gỡ được). Phát tối đa 9 xung SCL + STOP để giải phóng bus.
void recoverI2cBus() {
    pinMode(PIN_I2C_SDA, INPUT_PULLUP);
    pinMode(PIN_I2C_SCL, INPUT_PULLUP);
    delayMicroseconds(50);
    Serial.printf("[I2C] Mức chân trước khi khởi tạo: SDA=%d, SCL=%d (bình thường là 1, 1)\n",
                  digitalRead(PIN_I2C_SDA), digitalRead(PIN_I2C_SCL));
    if (digitalRead(PIN_I2C_SDA) == HIGH) return;

    pinMode(PIN_I2C_SCL, OUTPUT_OPEN_DRAIN);
    for (uint8_t i = 0; i < 9 && digitalRead(PIN_I2C_SDA) == LOW; i++) {
        digitalWrite(PIN_I2C_SCL, LOW);
        delayMicroseconds(10);
        digitalWrite(PIN_I2C_SCL, HIGH);
        delayMicroseconds(10);
    }
    // Điều kiện STOP: SDA từ LOW lên HIGH khi SCL đang HIGH
    digitalWrite(PIN_I2C_SCL, LOW);
    pinMode(PIN_I2C_SDA, OUTPUT_OPEN_DRAIN);
    digitalWrite(PIN_I2C_SDA, LOW);
    delayMicroseconds(10);
    digitalWrite(PIN_I2C_SCL, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_I2C_SDA, HIGH);
    delayMicroseconds(10);
    pinMode(PIN_I2C_SDA, INPUT_PULLUP);
    Serial.printf("[I2C] Đã thử gỡ kẹt bus, SDA=%d\n", digitalRead(PIN_I2C_SDA));
}

void logI2cDevices() {
    Serial.print(F("[I2C] Thiết bị phản hồi:"));
    uint8_t found = 0;
    for (uint8_t addr : {(uint8_t)0x40, (uint8_t)0x57, (uint8_t)0x68}) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0) {
            Serial.printf(" 0x%02X", addr);
            found++;
        }
    }
    Serial.println(found ? "" : " KHÔNG CÓ");
}

}  // namespace

DeviceManager::DeviceManager() {}

void DeviceManager::initBuzzer() {
    _buzzerDriver.init();
}

void DeviceManager::alertDisplayError() {
    _buzzerDriver.alertDisplayError();
}

bool DeviceManager::initDisplay(bool verbose) {
    _buzzerDriver.init(); // Luôn khởi tạo Buzzer trước khi khởi tạo màn hình
    if (_tftDriver.isReady()) return true;
    bool ok = _tftDriver.init(verbose);
    if (!ok) {
        alertDisplayError();
    }
    return ok;
}

bool DeviceManager::initDevices(bool verbose, std::function<void(int percent)> onProgress) {
    if (verbose) {
        Serial.println(F("\n=============================================="));
        Serial.println(F("     ESP32-S3 SMARTBOX - KHỞI TẠO NGOẠI VI    "));
        Serial.println(F("=============================================="));
    }

    // 1. Khởi tạo Còi báo (Buzzer) ĐẦU TIÊN -> Nấc 20%
    _buzzerDriver.init();
    if (onProgress) onProgress(20);

    // 2. Khởi tạo Màn hình TFT SPI (nếu chưa init trước đó) -> Nấc 25%
    bool tftOk = _tftDriver.isReady() ? true : _tftDriver.init(verbose);
    if (onProgress) onProgress(25);
    if (!tftOk) {
        Serial.println(F("[LỖI] Màn hình TFT khởi tạo thất bại!"));
        alertDisplayError();
        return false;
    }

    // 3. Khởi tạo I2C Bus chung cho PCA9685 và RTC DS3231
    if (verbose) {
        Serial.printf("[I2C] Bắt đầu I2C Bus: SDA=%d, SCL=%d, Tần số=100kHz\n", PIN_I2C_SDA, PIN_I2C_SCL);
    }
    recoverI2cBus();
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 100000);
    logI2cDevices();

    // 4. Khởi tạo Đồng hồ thời gian thực (RTC DS3231) -> Nấc 35%
    bool rtcOk = _rtcDriver.init(verbose);
    if (onProgress) onProgress(35);
    if (!rtcOk) {
        // RTC chỉ dùng để hiển thị giờ -> không chặn servo, công tắc và mạng
        Serial.println(F("[CẢNH BÁO] RTC DS3231 không phản hồi! Tủ vẫn chạy tiếp, giờ sẽ lấy từ Internet."));
    }

    // 5. Khởi tạo Driver điều khiển Servo (PCA9685) -> Nấc 50%
    bool pcaOk = _servoDriver.init(verbose);
    if (onProgress) onProgress(50);
    if (!pcaOk) {
        Serial.println(F("[LỖI] PCA9685 Servo Driver không phản hồi! Kiểm tra nguồn 5V và I2C (0x40)."));
        return false;
    }

    // 6. Khởi tạo 5 Công tắc hành trình (Limit Switches) -> Nấc 60%
    _limitSwitchDriver.init();
    if (onProgress) onProgress(60);

    // 7. Khởi tạo Bàn phím ma trận 4x4 (Keypad) -> Nấc 70%
    _keypadDriver.init();
    if (onProgress) onProgress(70);

    if (verbose) {
        Serial.println(F("=============================================="));
        Serial.printf("[TỔNG KẾT] TFT: %s | RTC: %s | PCA9685: %s | Switch: OK | Keypad: OK | Buzzer: OK\n",
                      tftOk ? "SẴN SÀNG" : "LỖI",
                      rtcOk ? "SẴN SÀNG" : "LỖI",
                      pcaOk ? "SẴN SÀNG" : "LỖI");
        Serial.println(F("==============================================\n"));
    }

    return true;
}

void DeviceManager::updateDevices() {
    _limitSwitchDriver.update();
    _keypadDriver.update();
    _buzzerDriver.update();
}

PcaServoDriver& DeviceManager::getServoDriver() {
    return _servoDriver;
}

LimitSwitchDriver& DeviceManager::getLimitSwitchDriver() {
    return _limitSwitchDriver;
}

KeypadDriver& DeviceManager::getKeypadDriver() {
    return _keypadDriver;
}

RtcDriver& DeviceManager::getRtcDriver() {
    return _rtcDriver;
}

BuzzerDriver& DeviceManager::getBuzzerDriver() {
    return _buzzerDriver;
}

TftDriver& DeviceManager::getTftDriver() {
    return _tftDriver;
}
