#pragma once
#include "../../IScene.h"

class SceneManager;
class DeviceManager;

enum class LoadingMode {
    CHECK_BOX,     // Kiểm tra còn ngăn tủ kích cỡ đã chọn
    CREATE_ORDER,  // Khởi tạo đơn hàng & mã thanh toán
    VERIFY_OTP     // Xác thực mã nhận đồ OTP
};

class SceneLoading : public IScene {
public:
    SceneLoading();
    void init(SceneManager* sceneManager, DeviceManager* deviceManager);
    void setMode(LoadingMode mode);
    void setVerifyOtp(const char* otp);
    void enter() override;
    void update() override;
    void exit() override;

    // Phản hồi từ Server qua MQTT
    void onBoxAvailableResult(bool available, int assignedBox);
    void showError(const char* title, const char* msg);

private:
    enum class State {
        SPINNING,
        ERROR_NO_BOX,
        ERROR_ALERT,
        TIMEOUT
    };

    SceneManager* _sceneManager;
    DeviceManager* _deviceManager;
    LoadingMode _mode;
    State _state;
    unsigned long _enterTime;
    unsigned long _lastAnimTime;
    unsigned long _errorEnterTime;
    uint8_t _animStep;
    char _verifyOtp[10];
    char _errorTitle[32];
    char _errorMsg[64];

    void renderBase();
    void updateSpinner();
    void renderErrorNoBox();
    void renderErrorAlert();
    void renderTimeout();
};
