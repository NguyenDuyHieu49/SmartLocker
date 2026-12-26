#pragma once
#include <Arduino.h>

class IScene {
public:
    virtual ~IScene() = default;
    virtual void enter() = 0;
    virtual void update() = 0;
    virtual void exit() = 0;
};
