#pragma once
#include "../../IScene.h"

class SceneManager;
class DeviceManager;

class SceneMainMenu : public IScene {
public:
    SceneMainMenu();
    void init(SceneManager* sceneManager, DeviceManager* deviceManager = nullptr);
    void enter() override;
    void update() override;
    void exit() override;

private:
    SceneManager* _sceneManager;
    DeviceManager* _deviceManager;
    unsigned long _enterTime;
};
