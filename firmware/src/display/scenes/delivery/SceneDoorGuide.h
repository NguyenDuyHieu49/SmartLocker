#pragma once
#include "../../IScene.h"

class SceneManager;
class DeviceManager;

class SceneDoorGuide : public IScene {
public:
    enum class Mode {
        SENDING,
        PICKUP
    };

    enum class Step {
        GUIDE,                  // Label HƯỚNG DẪN: Nhấn A mở tủ x
        SENDING,                // Đếm ngược 3p, theo dõi cảm biến cửa
        TIMEOUT_OPEN            // Hết 3p cửa chưa đóng: còi hú, nhấp nháy cảnh báo
    };

    SceneDoorGuide();
    void init(SceneManager* sceneManager, DeviceManager* deviceManager);
    void setMode(Mode mode) { _mode = mode; }
    void setBoxIndex(int boxIndex) { _boxIndex = boxIndex; }
    void setAutoOpen(bool autoOpen) { _autoOpen = autoOpen; }
    void enter() override;
    void update() override;
    void exit() override;

private:
    void renderGuide();
    void renderSendingBase();
    void updateSendingClock();
    void updateDoorStatus(bool forceRedraw = false);
    void renderTimeoutOpen();
    void updateBlinkTimeoutOpen();
    void completeOrder(bool isAutoTimeout);

    SceneManager* _sceneManager;
    DeviceManager* _deviceManager;

    Mode _mode;
    Step _step;
    int _boxIndex;
    int _secondsRemaining;
    unsigned long _lastTickTime;
    bool _lastDoorClosed;

    unsigned long _lastAlarmTime;
    bool _alarmSounding;
    bool _isAlarmMuted;
    unsigned long _blinkTime;
    bool _blinkState;
    unsigned long _doorWarningUntil;
    bool _autoOpen;
    unsigned long _confirmAt = 0; // != 0: đang chờ gửi xác nhận hoàn tất (chế độ không cảm biến)
};
