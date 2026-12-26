#include "SceneManager.h"
#include "SystemConfig.h"
#include "../devices/DeviceManager.h"
#include "../storage/StorageManager.h"
#include "../network/NetworkManager.h"
#include "../network/WebServerService.h"

SceneManager::SceneManager() 
    : _currentSceneId(SceneId::SPLASH), 
      _currentScene(nullptr),
      _deviceManager(nullptr),
      _storageManager(nullptr),
      _mqttService(nullptr),
      _lastActivityTime(0),
      _canTransitionToIdle(true) {}

void SceneManager::init() {
    switchTo(SceneId::SPLASH);
}

void SceneManager::resetInactivityTimer() {
    _lastActivityTime = millis();
}

void SceneManager::switchTo(SceneId sceneId) {
    // Kiểm tra cờ cho phép chuyển sang màn hình Chờ (IDLE)
    if (sceneId == SceneId::IDLE && !_canTransitionToIdle) {
        Serial.println(F("[SCENE] CHẶN chuyển sang SceneIdle do hệ thống đang có lỗi/sự cố (_canTransitionToIdle = false)!"));
        return;
    }

    if (_currentScene) {
        _currentScene->exit();
    }
    _currentSceneId = sceneId;
    resetInactivityTimer();

    switch (sceneId) {
        case SceneId::SPLASH:
            _currentScene = &_sceneSplash;
            break;
        case SceneId::MAIN_MENU:
            _currentScene = &_sceneMainMenu;
            break;
        case SceneId::IDLE:
            _currentScene = &_sceneIdle;
            break;
        case SceneId::ALERT:
            _currentScene = &_sceneAlert;
            break;
        case SceneId::BOX_SELECT:
            _currentScene = &_sceneBoxSelect;
            break;
        case SceneId::CONFIRM:
            _currentScene = &_sceneConfirm;
            break;
        case SceneId::ORDER_SUMMARY:
            _currentScene = &_sceneOrderSummary;
            break;
        case SceneId::LOADING:
            _currentScene = &_sceneLoading;
            break;
        case SceneId::PAYMENT:
            _currentScene = &_scenePayment;
            break;
        case SceneId::OVERDUE:
            _currentScene = &_sceneOverdue;
            break;
        case SceneId::RESULT:
            _currentScene = &_sceneResult;
            break;
        case SceneId::DOOR_GUIDE:
            _currentScene = &_sceneDoorGuide;
            break;
        case SceneId::KEYPAD:
            _currentScene = &_sceneKeypad;
            break;
        case SceneId::SUPPORT:
            _currentScene = &_sceneHelp;
            break;
        default:
            _currentScene = nullptr;
            break;
    }
    if (_currentScene) {
        _currentScene->enter();
    }
}

void SceneManager::update() {
    // 1. Nếu có phím bấm từ bất kỳ màn hình nào -> reset bộ đếm thời gian
    if (_deviceManager && _deviceManager->getKeypadDriver().hasKey()) {
        resetInactivityTimer();
    }

    // 2. Sau 5 phút không thao tác ở bất kỳ scene nào -> chuyển sang IDLE nếu cờ cho phép (không có lỗi/sự cố)
    if (_canTransitionToIdle && _currentSceneId != SceneId::IDLE && _currentSceneId != SceneId::SPLASH) {
        if (millis() - _lastActivityTime >= SCENE_INACTIVITY_TIMEOUT_MS) {
            Serial.println(F("[SCENE] 5 phút không có thao tác -> Tự động chuyển về màn hình Chờ (SceneIdle)."));
            switchTo(SceneId::IDLE);
        }
    }

    if (_currentScene) {
        _currentScene->update();
    }
}

SceneId SceneManager::getCurrentSceneId() const {
    return _currentSceneId;
}

bool SceneManager::runBootSequence(DeviceManager& deviceManager, 
                                   StorageManager& storageManager, 
                                   NetworkManager& networkManager, 
                                   WebServerService& webServerService) {
    _deviceManager = &deviceManager;
    _storageManager = &storageManager;
    resetInactivityTimer();

    // 1. Khởi tạo Màn hình TFT (Buzzer đã được init trước)
    if (!deviceManager.initDisplay(true)) {
        Serial.println(F("[LỖI] Khởi tạo màn hình TFT thất bại trong Boot Sequence!"));
        deviceManager.alertDisplayError();
        return false;
    }
    SceneSplash::initTft(&deviceManager.getTftDriver());
    _sceneAlert.init(&deviceManager.getTftDriver());
    _sceneIdle.init(&deviceManager, this);
    _sceneMainMenu.init(this, &deviceManager);
    _sceneBoxSelect.init(this, &deviceManager);
    _sceneLoading.init(this, &deviceManager);
    _sceneConfirm.init(this, &deviceManager);
    _sceneOrderSummary.init(this, &deviceManager);
    _scenePayment.init(this, &deviceManager);
    _sceneOverdue.init(this, &deviceManager);
    _sceneResult.init(this, &deviceManager);
    _sceneDoorGuide.init(this, &deviceManager);
    _sceneKeypad.init(this, &deviceManager);
    _sceneHelp.init(this, &deviceManager);

    switchTo(SceneId::SPLASH);

    // 0%
    SceneSplash::printProgress(0, "Khoi dong man hinh TFT OK");

    // 2. Storage Manager (Flash NVS) -> Nấc 15%
    if (!storageManager.init()) {
        Serial.println(F("[LỖI] Khởi tạo Flash NVS thất bại!"));
        _sceneAlert.setErrorMessage(F("Loi Flash NVS:\nKhong the doc/ghi bo nho!"));
        switchTo(SceneId::ALERT);
        return false;
    }
    SceneSplash::printProgress(15, "Khoi tao Flash NVS OK");

    // 3. Khởi tạo các ngoại vi phần cứng (Nấc 20% -> 70%)
    bool devOk = deviceManager.initDevices(true, [](int percent) {
        const char* msg = "Khoi tao ngoai vi...";
        if (percent == 20) msg = "Khoi tao Coi bao (Buzzer)...";
        else if (percent == 25) msg = "Man hinh TFT san sang...";
        else if (percent == 35) msg = "Khoi tao RTC DS3231...";
        else if (percent == 50) msg = "Khoi tao PCA9685 Servo...";
        else if (percent == 60) msg = "Khoi tao Cong tac cua...";
        else if (percent == 70) msg = "Khoi tao Ban phim 4x4...";
        SceneSplash::printProgress(percent, msg);
    });

    if (!devOk) {
        _sceneAlert.setErrorMessage(F("Loi ngoai vi:\nPCA9685 (Servo)\nkhong phan hoi tren I2C!"));
        switchTo(SceneId::ALERT);
        return false;
    }

    // 3. 30% còn lại chạy trong 2 giây (từ 70% đến 100%) khi phần cứng không có lỗi
    for (int p = 73; p <= 100; p += 3) {
        delay(200);
        const char* msg = (p >= 100) ? "Khoi dong hoan tat 100%!" : "Kiem tra he thong san sang...";
        SceneSplash::printProgress(p, msg);
    }

    // 4. Dừng 1.5s tại 100% trước khi chuyển sang giao diện Menu
    delay(1500);

    // 5. Chuyển sang màn hình Menu
    switchTo(SceneId::MAIN_MENU);

    // 6. Khởi động mạng WiFi/AP và WebServer sau khi đã vào Menu
    networkManager.init(&storageManager);
    deviceManager.getRtcDriver().startNtpFallback();
    webServerService.init(&networkManager, &storageManager, &deviceManager);

    return true;
}
