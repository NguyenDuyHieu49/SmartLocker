#pragma once
#include <Arduino.h>

// ==========================================
// GPIO PIN CONFIGURATION - ESP32-S3
// ==========================================

// I2C Pins (PCA9685 Servo Driver & RTC DS3231)
constexpr int PIN_I2C_SDA = 8;
constexpr int PIN_I2C_SCL = 9;

// SPI / Display Pins (TFT Display - Non-Touch)
constexpr int PIN_TFT_MOSI = 11;
constexpr int PIN_TFT_SCLK = 12;
constexpr int PIN_TFT_CS   = 10;
constexpr int PIN_TFT_DC   = 2;
constexpr int PIN_TFT_RST  = 14;
constexpr int PIN_TFT_BL   = 15;

// Limit Switches (5 Box Limit / Reed Switches)
constexpr int PIN_LIMIT_SWITCH_1 = 4;
constexpr int PIN_LIMIT_SWITCH_2 = 5;
constexpr int PIN_LIMIT_SWITCH_3 = 6;
constexpr int PIN_LIMIT_SWITCH_4 = 7;
constexpr int PIN_LIMIT_SWITCH_5 = 47;

constexpr int LIMIT_SWITCH_PINS[5] = {
    PIN_LIMIT_SWITCH_1,
    PIN_LIMIT_SWITCH_2,
    PIN_LIMIT_SWITCH_3,
    PIN_LIMIT_SWITCH_4,
    PIN_LIMIT_SWITCH_5
};

// 4x4 Matrix Keypad Pins (Rows: Output/Scan, Cols: Input Pullup)
constexpr int PIN_KEYPAD_ROW_1 = 17;
constexpr int PIN_KEYPAD_ROW_2 = 18;
constexpr int PIN_KEYPAD_ROW_3 = 21;
constexpr int PIN_KEYPAD_ROW_4 = 38;

constexpr int PIN_KEYPAD_COL_1 = 39;
constexpr int PIN_KEYPAD_COL_2 = 40;
constexpr int PIN_KEYPAD_COL_3 = 41;
constexpr int PIN_KEYPAD_COL_4 = 42;

constexpr int KEYPAD_ROW_PINS[4] = {
    PIN_KEYPAD_ROW_1,
    PIN_KEYPAD_ROW_2,
    PIN_KEYPAD_ROW_3,
    PIN_KEYPAD_ROW_4
};

constexpr int KEYPAD_COL_PINS[4] = {
    PIN_KEYPAD_COL_1,
    PIN_KEYPAD_COL_2,
    PIN_KEYPAD_COL_3,
    PIN_KEYPAD_COL_4
};

// Buzzer Pin (Báo động mở cửa quá lâu / lỗi kẹt cửa)
constexpr int PIN_BUZZER = 16;

// Led for test
constexpr int PIN_LED_TEST = 48;