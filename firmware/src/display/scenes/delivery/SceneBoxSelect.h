#pragma once
#include "../../IScene.h"

class SceneManager;
class DeviceManager;

class SceneBoxSelect : public IScene {
public:
    SceneBoxSelect();
    void init(SceneManager* sceneManager, DeviceManager* deviceManager);
    void enter() override;
    void update() override;
    void exit() override;

private:
    SceneManager* _sceneManager;
    DeviceManager* _deviceManager;
    uint8_t _selectedSize; // 1 = Bé (10x10x10), 2 = Vừa (20x10x10), 3 = Lớn (30x10x10)

    void renderScreen();
};
