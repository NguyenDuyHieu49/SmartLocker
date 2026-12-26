#pragma once
#include "../../IScene.h"

class SceneManager;
class DeviceManager;

class SceneOrderSummary : public IScene {
public:
    SceneOrderSummary();
    void init(SceneManager* sceneManager, DeviceManager* deviceManager);
    void enter() override;
    void update() override;
    void exit() override;

private:
    SceneManager* _sceneManager;
    DeviceManager* _deviceManager;

    void renderScreen();
};
