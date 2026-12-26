#include "SceneConfirm.h"
#include "../../SceneManager.h"
#include "../../../devices/DeviceManager.h"

SceneConfirm::SceneConfirm() 
    : _sceneManager(nullptr), 
      _deviceManager(nullptr), 
      _selectedPackage(1) {}

void SceneConfirm::init(SceneManager* sceneManager, DeviceManager* deviceManager) {
    _sceneManager = sceneManager;
    _deviceManager = deviceManager;
}

void SceneConfirm::enter() {
    if (_sceneManager) {
        _sceneManager->getRentOrder().days = 1;
        _sceneManager->getSceneKeypad().setMode(KeypadMode::ENTER_RECIPIENT_PHONE);
        _sceneManager->switchTo(SceneId::KEYPAD);
    }
}

void SceneConfirm::renderPackageSelect() {}

void SceneConfirm::update() {}

void SceneConfirm::exit() {}
