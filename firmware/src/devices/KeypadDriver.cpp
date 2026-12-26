#include "KeypadDriver.h"
#include "PinConfig.h"

// Bản đồ ma trận phím 4x4
constexpr byte KEYPAD_ROWS = 4;
constexpr byte KEYPAD_COLS = 4;

static char s_keymap[KEYPAD_ROWS][KEYPAD_COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

static byte s_rowPins[KEYPAD_ROWS] = {
    PIN_KEYPAD_ROW_1,
    PIN_KEYPAD_ROW_2,
    PIN_KEYPAD_ROW_3,
    PIN_KEYPAD_ROW_4
};

static byte s_colPins[KEYPAD_COLS] = {
    PIN_KEYPAD_COL_1,
    PIN_KEYPAD_COL_2,
    PIN_KEYPAD_COL_3,
    PIN_KEYPAD_COL_4
};

KeypadDriver::KeypadDriver() : _keypad(nullptr), _lastKey('\0') {}

KeypadDriver::~KeypadDriver() {
    if (_keypad) {
        delete _keypad;
        _keypad = nullptr;
    }
}

void KeypadDriver::init() {
    Serial.println(F("[Keypad] Khởi tạo bàn phím ma trận 4x4:"));
    Serial.printf("  - Rows GPIO: %d, %d, %d, %d\n", s_rowPins[0], s_rowPins[1], s_rowPins[2], s_rowPins[3]);
    Serial.printf("  - Cols GPIO: %d, %d, %d, %d\n", s_colPins[0], s_colPins[1], s_colPins[2], s_colPins[3]);

    if (!_keypad) {
        _keypad = new Keypad(makeKeymap(s_keymap), s_rowPins, s_colPins, KEYPAD_ROWS, KEYPAD_COLS);
        _keypad->setDebounceTime(20);
    }
    Serial.println(F("[Keypad] THÀNH CÔNG! Sẵn sàng quét phím."));
}

void KeypadDriver::update() {
    if (!_keypad) return;
    char key = _keypad->getKey();
    if (key != NO_KEY) {
        _lastKey = key;
        Serial.printf("[Keypad] Đã bấm phím: '%c'\n", _lastKey);
    }
}

char KeypadDriver::getKey() {
    char k = _lastKey;
    _lastKey = '\0'; // Đọc xong reset lại
    return k;
}

bool KeypadDriver::hasKey() {
    return _lastKey != '\0';
}
