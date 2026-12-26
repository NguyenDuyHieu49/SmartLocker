#pragma once
#include "../../IScene.h"

class SceneManager;
class DeviceManager;

class SceneHelp : public IScene {
public:
    enum class State {
        MENU,
        SEND_GUIDE,
        PICKUP_GUIDE,
        PRICE_LIST
    };

    SceneHelp();
    void init(SceneManager* sceneManager, DeviceManager* deviceManager);
    void enter() override;
    void update() override;
    void exit() override;

private:
    void renderMenu();
    void renderSendGuide();
    void renderPickupGuide();
    void renderPriceList();

    SceneManager* _sceneManager;
    DeviceManager* _deviceManager;
    State _state;
};
