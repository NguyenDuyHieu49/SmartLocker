#pragma once
#include <Arduino.h>
#include "IScene.h"
#include "scenes/system/SceneSplash.h"
#include "scenes/system/SceneMainMenu.h"
#include "scenes/system/SceneIdle.h"
#include "scenes/common/SceneAlert.h"
#include "scenes/common/SceneLoading.h"
#include "scenes/delivery/SceneBoxSelect.h"
#include "scenes/delivery/SceneConfirm.h"
#include "scenes/payment/ScenePayment.h"
#include "scenes/payment/SceneOverdue.h"
#include "scenes/delivery/SceneResult.h"
#include "scenes/delivery/SceneDoorGuide.h"
#include "scenes/delivery/SceneKeypad.h"
#include "scenes/delivery/SceneOrderSummary.h"
#include "scenes/system/SceneHelp.h"

class DeviceManager;
class StorageManager;
class NetworkManager;
class WebServerService;
class MqttService;

enum class BoxSize {
    SMALL = 0,   // Bé: 10x10x10
    MEDIUM = 1,  // Vừa: 20x10x10
    LARGE = 2    // Lớn: 30x10x10
};

struct RentOrder {
    BoxSize size = BoxSize::SMALL;
    int days = 3;
    uint32_t price = 4000;
    int assignedBox = -1;
    char otp[9] = "";
    char senderPhone[16] = "";
    char qrCode[384] = "";
    char orderCode[32] = "";
};

// Liệt kê toàn bộ các Scene trong hệ thống SmartBox
enum class SceneId {
    SPLASH,         // Màn hình khởi động logo, nạp phần cứng
    IDLE,           // Màn hình chờ (screensaver, chạm để bắt đầu)
    MAIN_MENU,      // Chọn chức năng: Gửi hàng / Nhận hàng / Hỗ trợ
    BOX_SELECT,     // Chọn kích cỡ / ngăn tủ trống
    KEYPAD,         // Bàn phím nhập SĐT / mã OTP
    CONFIRM,        // Chọn gói thời gian lưu đồ (gói 1, gói 2)
    ORDER_SUMMARY,  // Xác nhận đơn gửi trước khi server tạo OTP
    PAYMENT,        // Quét mã QR thanh toán (VietQR/Momo)
    OVERDUE,        // Báo nhận trễ & thu phụ phí lưu kho
    LOADING,        // Vòng xoay chờ xử lý server / mở tủ
    DOOR_GUIDE,     // Hướng dẫn mở ngăn, bỏ/lấy đồ, nhắc đóng tủ
    RESULT,         // Báo hoàn tất thành công (mã lấy đồ, cảm ơn)
    ALERT,          // Báo lỗi (kẹt cửa, mất mạng, mã sai)
    SUPPORT,        // Trợ giúp / Hotline CSKH / QR Zalo OA
    ADMIN_AUTH,     // Nhập mã bảo mật kỹ thuật viên
    HOME,           // Dashboard kỹ thuật tổng quan 5 ngăn
    BOX_DETAIL,     // Chi tiết & test từng ngăn tủ
    SETTINGS        // Cài đặt WiFi, calibrate servo, độ sáng màn hình
};

class SceneManager {
public:
    SceneManager();
    void init();
    void switchTo(SceneId sceneId);
    void update();
    SceneId getCurrentSceneId() const;

    bool runBootSequence(DeviceManager& deviceManager, 
                         StorageManager& storageManager, 
                         NetworkManager& networkManager, 
                         WebServerService& webServerService);

    SceneAlert& getSceneAlert() { return _sceneAlert; }
    SceneLoading& getSceneLoading() { return _sceneLoading; }
    SceneOverdue& getSceneOverdue() { return _sceneOverdue; }
    SceneKeypad& getSceneKeypad() { return _sceneKeypad; }
    SceneDoorGuide& getSceneDoorGuide() { return _sceneDoorGuide; }
    SceneOrderSummary& getSceneOrderSummary() { return _sceneOrderSummary; }
    SceneHelp& getSceneHelp() { return _sceneHelp; }
    RentOrder& getRentOrder() { return _currentOrder; }
    StorageManager* getStorageManager() { return _storageManager; }
    DeviceManager* getDeviceManager() { return _deviceManager; }
    void setMqttService(MqttService* mqttService) { _mqttService = mqttService; }
    MqttService* getMqttService() { return _mqttService; }
    void resetInactivityTimer();

    bool canTransitionToIdle() const { return _canTransitionToIdle; }
    void setAllowIdleTransition(bool allow) { _canTransitionToIdle = allow; }

private:
    SceneId _currentSceneId;
    IScene* _currentScene;
    DeviceManager* _deviceManager;
    StorageManager* _storageManager;
    MqttService* _mqttService;
    unsigned long _lastActivityTime;
    bool _canTransitionToIdle;

    RentOrder _currentOrder;

    SceneSplash _sceneSplash;
    SceneMainMenu _sceneMainMenu;
    SceneIdle _sceneIdle;
    SceneAlert _sceneAlert;
    SceneBoxSelect _sceneBoxSelect;
    SceneConfirm _sceneConfirm;
    SceneOrderSummary _sceneOrderSummary;
    SceneLoading _sceneLoading;
    ScenePayment _scenePayment;
    SceneOverdue _sceneOverdue;
    SceneResult _sceneResult;
    SceneDoorGuide _sceneDoorGuide;
    SceneKeypad _sceneKeypad;
    SceneHelp _sceneHelp;
};
