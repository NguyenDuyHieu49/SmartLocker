#pragma once
#include "../../IScene.h"

class SceneManager;
class DeviceManager;

class ScenePayment : public IScene {
public:
    ScenePayment();
    void init(SceneManager* sceneManager, DeviceManager* deviceManager);
    void enter() override;
    void update() override;
    void exit() override;

private:
    SceneManager* _sceneManager;
    DeviceManager* _deviceManager;
    unsigned long _enterTime;
    unsigned long _lastTickTime;
    int _secondsRemaining;

    void renderScreen();
    void updateCountdown();
};
