#include "SceneMainMenu.h"
#include "../../SceneManager.h"
#include "../../../devices/DeviceManager.h"
#include "../../../storage/StorageManager.h"

SceneMainMenu::SceneMainMenu() 
    : _sceneManager(nullptr), _deviceManager(nullptr), _enterTime(0) {}

void SceneMainMenu::init(SceneManager* sceneManager, DeviceManager* deviceManager) {
    _sceneManager = sceneManager;
    _deviceManager = deviceManager;
}

void SceneMainMenu::enter() {
    Serial.println(F("\n=============================================="));
    Serial.println(F("[UI] Đang hiện màn hình Menu"));
    Serial.println(F("==============================================\n"));

    bool canRent = true;

    if (_deviceManager) {
        _deviceManager->getTftDriver().renderMainMenu(canRent);
    }
    _enterTime = millis();
}

void SceneMainMenu::update() {
    // 1. Kiểm tra phím bấm khi đang ở Menu
    if (_deviceManager) {
        KeypadDriver& keypad = _deviceManager->getKeypadDriver();
        if (keypad.hasKey()) {
            char key = keypad.getKey();
            _enterTime = millis(); // Reset thời gian chờ
            Serial.printf("[MENU] Đã bấm phím '%c' trên bàn phím.\n", key);

            bool canRent = true;

            if (key == '1') {
                if (canRent) {
                    Serial.println(F("[MENU] -> Chức năng: THUÊ TỦ (GỬI ĐỒ)"));
                    if (_sceneManager) {
                        _sceneManager->switchTo(SceneId::BOX_SELECT);
                    }
                } else {
                    Serial.println(F("[MENU] -> TẤT CẢ TỦ ĐÃ ĐẦY! Không thể thuê lúc này."));
                    _deviceManager->getBuzzerDriver().beep(150);
                }
            } else if (key == '2') {
                Serial.println(F("[MENU] -> Chức năng: NHẬN ĐỒ (PICK-UP)"));
                if (_sceneManager) {
                    _sceneManager->getSceneKeypad().setMode(KeypadMode::ENTER_PICKUP_OTP);
                    _sceneManager->switchTo(SceneId::KEYPAD);
                }
            } else if (key == '3') {
                Serial.println(F("[MENU] -> Chức năng: HƯỚNG DẪN (SUPPORT)"));
                if (_sceneManager) {
                    _sceneManager->switchTo(SceneId::SUPPORT);
                }
            } else if (key == 'C' || key == 'B' || key == '*') {
                Serial.println(F("[MENU] -> Phím C/B: Quay về màn hình Chờ (IDLE)"));
                if (_sceneManager) {
                    _sceneManager->switchTo(SceneId::IDLE);
                }
            }
        }
    }
}

void SceneMainMenu::exit() {}
