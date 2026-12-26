#pragma once
#include <Arduino.h>
#include <Keypad.h>

class KeypadDriver {
public:
    KeypadDriver();
    ~KeypadDriver();
    void init();
    void update();
    char getKey();
    bool hasKey();

private:
    Keypad* _keypad;
    char _lastKey;
};
