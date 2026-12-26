#pragma once
#include "../../IScene.h"
#include "../../../storage/StorageManager.h"

class SceneManager;
class DeviceManager;

class SceneConfirm : public IScene {
public:
    SceneConfirm();
    void init(SceneManager* sceneManager, DeviceManager* deviceManager);
    void enter() override;
    void update() override;
    void exit() override;

private:
    SceneManager* _sceneManager;
    DeviceManager* _deviceManager;
    uint8_t _selectedPackage; // 1 = Gói 1, 2 = Gói 2
    BoxPricingConfig _boxConfig;

    void renderPackageSelect();
};
