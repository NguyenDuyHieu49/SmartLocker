#pragma once
#include <Arduino.h>

class OtaUpdateService {
public:
    OtaUpdateService();
    void init();
    void update();
};
