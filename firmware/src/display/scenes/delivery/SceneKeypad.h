#pragma once
#include "../../IScene.h"

class SceneManager;
class DeviceManager;

enum class KeypadMode {
    ENTER_RECIPIENT_PHONE, // Nhập SĐT người gửi/nhận
    ENTER_PICKUP_OTP,      // Nhập mã OTP/PIN khi nhận đồ
    ENTER_ADMIN_PIN        // Nhập mã kỹ thuật viên
};

class SceneKeypad : public IScene {
public:
    SceneKeypad();
    void init(SceneManager* sceneManager, DeviceManager* deviceManager);
    void setMode(KeypadMode mode);
    void enter() override;
    void update() override;
    void exit() override;

private:
    void renderScreen();
    void updateInputDisplay();

    SceneManager* _sceneManager;
    DeviceManager* _deviceManager;
    KeypadMode _mode;
    char _buffer[16];
    uint8_t _len;
    bool _hasError;
    unsigned long _errorShowTime;
};
