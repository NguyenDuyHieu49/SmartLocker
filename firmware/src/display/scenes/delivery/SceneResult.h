#pragma once
#include "../../IScene.h"

class SceneManager;
class DeviceManager;

class SceneResult : public IScene {
public:
    SceneResult();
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
