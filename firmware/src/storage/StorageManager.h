#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "SystemConfig.h"

#include <vector>

struct SavedWifi {
    String ssid;
    String pass;
};

enum class OrderStatus : uint8_t {
    EMPTY = 0,
    COMPLETED = 1,
    PENDING_REVIEW = 2
};

// Cấu trúc dữ liệu lưu trữ trạng thái 1 ngăn tủ vào Flash NVS
struct BoxRecord {
    uint8_t boxIndex;
    bool isOccupied;           // Có đang chứa đồ không
    bool isSuspended;          // Tủ tạm ngưng sử dụng do sự cố
    uint8_t orderStatus;       // 0: EMPTY, 1: COMPLETED, 2: PENDING_REVIEW
    char recipientPhone[16];   // SĐT người nhận / người gửi
    char pickupOtp[10];        // Mã OTP lấy đồ (8 chữ số + '\0')
    uint32_t storedTimestamp;  // Thời điểm bỏ đồ vào tủ
};

struct BoxPricingConfig {
    char size[8] = "S";
    char dimensions[16] = "10x10x10";
    uint32_t basePrice = 5000;
    uint32_t overduePricePerDay = 2000;
    uint8_t maxOverdueDays = 3;
};

class StorageManager {
public:
    StorageManager();
    bool init();

    // 1. Quản lý cấu hình mạng & hệ thống (NVS)
    bool saveWiFiConfig(const char* ssid, const char* pass);
    bool loadWiFiConfig(String& ssid, String& pass);
    bool addOrUpdateWifi(const char* ssid, const char* pass);
    bool removeWifi(const char* ssid);
    std::vector<SavedWifi> getSavedWifiList();
    bool getWifiPassword(const char* ssid, String& outPass);
    
    bool saveServoCalib(uint8_t channel, int lockAngle, int unlockAngle);
    bool loadServoCalib(uint8_t channel, int& lockAngle, int& unlockAngle);

    bool saveMqttConfig(const char* broker, int port, const char* user, const char* pass, const char* deviceId);
    bool loadMqttConfig(String& broker, int& port, String& user, String& pass, String& deviceId);

    // Cấu hình bảng giá và kích thước ngăn tủ từ Server Admin
    bool saveBoxPricingConfig(uint8_t boxIndex, const BoxPricingConfig& cfg);
    bool loadBoxPricingConfig(uint8_t boxIndex, BoxPricingConfig& cfg);

    // 2. Quản lý trạng thái ngăn tủ (Đảm bảo cúp điện không mất dữ liệu)
    bool saveBoxRecord(uint8_t boxIndex, const BoxRecord& record);
    bool loadBoxRecord(uint8_t boxIndex, BoxRecord& record);
    bool clearBoxRecord(uint8_t boxIndex);
    bool isBoxOccupied(uint8_t boxIndex);
    bool isBoxSuspended(uint8_t boxIndex);
    int getAvailableBoxCount();
    int findAvailableBoxForSize(int sizeIndex); // 0: Bé, 1: Vừa, 2: Lớn

    // 3. Quản lý bộ đệm sự kiện ngoại tuyến (Offline Event Queue)
    bool saveOfflineEvent(const char* eventJson);
    bool hasOfflineEvents();
    String popOfflineEvent();

private:
    Preferences _prefs;
};
