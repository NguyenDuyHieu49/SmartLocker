#pragma once
#include "../../IScene.h"

class DeviceManager;
class SceneManager;

class SceneIdle : public IScene {
public:
    SceneIdle();
    void init(DeviceManager* deviceManager, SceneManager* sceneManager);
    void enter() override;
    void update() override;
    void exit() override;

    void resetIdleTimer();

private:
    DeviceManager* _deviceManager;
    SceneManager* _sceneManager;
    unsigned long _lastTickTime;
};
