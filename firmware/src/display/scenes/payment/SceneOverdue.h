#pragma once
#include <Arduino.h>
#include "../../IScene.h"

class SceneManager;
class DeviceManager;

class SceneOverdue : public IScene {
public:
    SceneOverdue();
    void init(SceneManager* sceneManager, DeviceManager* deviceManager);

    void enter() override;
    void update() override;
    void exit() override;

    void setOverdue(int days, uint32_t pricePerDay = 3000, int boxNumber = 1);

private:
    void renderScreen();

    SceneManager* _sceneManager;
    DeviceManager* _deviceManager;

    int _overdueDays;
    uint32_t _pricePerDay;
    int _boxNumber;
};
