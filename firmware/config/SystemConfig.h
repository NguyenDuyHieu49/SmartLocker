#pragma once
#include <Arduino.h>

// ==========================================
// SYSTEM CONFIGURATION & HARDWARE PARAMETERS
// ==========================================

// Box Settings
constexpr uint8_t TOTAL_BOXES        = 5; // Tổng số kênh ngoại vi (4 ngăn gửi + 1 cửa kỹ thuật)
constexpr uint8_t TOTAL_RENTAL_BOXES = 4; // Số ngăn tủ cho khách gửi đồ (index 0..3)
constexpr uint8_t TECH_DOOR_INDEX    = 4; // Kênh servo 5 (index 4) là CỬA KỸ THUẬT tủ

// Kích thước chuẩn từng ngăn phần cứng: Ngăn 1, 2 là S; Ngăn 3 là M; Ngăn 4 là S
inline const char* getHardwareBoxSize(uint8_t boxIndex) {
    switch (boxIndex) {
        case 0: return "S"; // Ngăn 1
        case 1: return "S"; // Ngăn 2
        case 2: return "M"; // Ngăn 3
        case 3: return "L"; // Ngăn 4
        default: return "TECH"; // Kênh 5: Cửa kỹ thuật
    }
}

// I2C Devices Addresses
constexpr uint8_t PCA9685_I2C_ADDR    = 0x40; // Servo Driver
constexpr uint8_t RTC_DS3231_I2C_ADDR = 0x68; // Real Time Clock Module

// PCA9685 Servo Settings
constexpr float   PCA9685_SERVO_FREQ   = 50.0f; // 50Hz standard servo
constexpr int     SERVO_LOCKED_ANGLE   = 0;
constexpr int     SERVO_UNLOCKED_ANGLE = 90;

// false = tủ không có cảm biến cửa hoạt động: trạng thái cửa được SUY ĐOÁN, không phải đo thật.
//   - Mở chốt -> coi là mở. Khách bấm [A] -> coi là đã đóng.
//   - Admin/KTV mở -> tự coi là đã đóng sau DOOR_ASSUME_CLOSED_MS.
// Đổi lại thành true khi công tắc cửa đã hoạt động.
constexpr bool     DOOR_SENSORS_ENABLED      = false;
constexpr uint32_t DOOR_ASSUME_CLOSED_MS     = 15000;
// Chờ server nhận sự kiện "đã đóng" trước khi gửi xác nhận hoàn tất đơn
constexpr uint32_t DOOR_CONFIRM_DELAY_MS     = 1000;

// Mức tín hiệu chân công tắc khi CỬA ĐÓNG (INPUT_PULLUP): đấu NO = LOW, đấu NC = HIGH
constexpr uint8_t SWITCH_CLOSED_LEVEL        = LOW;

// Timing & Timeouts (milliseconds)
constexpr uint32_t SWITCH_DEBOUNCE_MS        = 50;
constexpr uint32_t SWITCH_SCAN_INTERVAL_MS    = 20;
constexpr uint32_t DOOR_WAIT_TIMEOUT_MS       = 15000; // Auto-close/lock timeout
constexpr uint32_t DOOR_SENDING_TIMEOUT_SEC   = 180;   // 3 phút đếm ngược gửi đồ (180 giây)
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS    = 10000;
// Server coi tủ mất kết nối sau 20 giây không có tin -> phải gửi thường xuyên hơn mốc này
constexpr uint32_t STATUS_REPORT_INTERVAL_MS  = 5000;
constexpr uint32_t SCENE_INACTIVITY_TIMEOUT_MS = 5 * 60 * 1000UL; // 5 phút không thao tác -> chuyển sang SceneIdle

// Display Brightness Settings (PWM: 0 - 255)
constexpr uint8_t TFT_BRIGHTNESS_ACTIVE       = 255; // Độ sáng 100% khi đang thao tác
constexpr uint8_t TFT_BRIGHTNESS_IDLE         = 50;  // Độ sáng ~20% khi ở màn hình Chờ (Idle)
