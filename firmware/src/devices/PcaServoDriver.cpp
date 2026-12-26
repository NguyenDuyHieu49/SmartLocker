#include "PcaServoDriver.h"
#include "SystemConfig.h"
#include <Wire.h>

// Độ rộng xung chuẩn theo micro-giây (us) cho RC Servo 180 độ (MG996R, SG90...)
constexpr uint16_t USMIN = 500;  // 0 độ (500us)
constexpr uint16_t USMAX = 2500; // 180 độ (2500us - dải 2000us khớp đúng 180 độ)

PcaServoDriver::PcaServoDriver() 
    : _pca(PCA9685_I2C_ADDR), _isReady(false) {}

bool PcaServoDriver::init(bool verbose) {
    if (verbose) Serial.print(F("[PCA9685] Đang khởi tạo Servo Driver (I2C 0x40)... "));
    
    if (!_pca.begin()) {
        Serial.println(F("[PCA9685] THẤT BẠI! Không tìm thấy PCA9685. Kiểm tra nguồn 5V và I2C."));
        _isReady = false;
        return false;
    }

    _isReady = true;
    _pca.setPWMFreq(PCA9685_SERVO_FREQ);
    if (verbose) Serial.printf("THÀNH CÔNG! Tần số xung: %.0f Hz\n", PCA9685_SERVO_FREQ);

    // Đưa cả 5 servo về vị trí KHÓA ban đầu
    if (verbose) Serial.println(F("[PCA9685] Đặt 5 chốt servo về trạng thái KHÓA (0 độ)..."));
    for (uint8_t i = 0; i < TOTAL_BOXES; i++) {
        lock(i, verbose);
        delay(20);
    }
    return true;
}

uint16_t PcaServoDriver::angleToPulse(int angle) {
    angle = constrain(angle, 0, 180);
    return map(angle, 0, 180, USMIN, USMAX);
}

void PcaServoDriver::setAngle(uint8_t channel, int angle, bool verbose) {
    if (!_isReady || channel >= 16) return;
    uint16_t us = angleToPulse(angle);
    _pca.writeMicroseconds(channel, us);
    if (verbose) {
        Serial.printf("[PCA9685] Kênh %d -> Xoay góc %d độ (%u us)\n", channel, angle, us);
    }
}

void PcaServoDriver::lock(uint8_t channel, bool verbose) {
    setAngle(channel, SERVO_LOCKED_ANGLE, verbose);
}

void PcaServoDriver::unlock(uint8_t channel) {
    setAngle(channel, SERVO_UNLOCKED_ANGLE);
}

bool PcaServoDriver::isReady() const {
    return _isReady;
}
