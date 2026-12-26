#include "NetworkManager.h"
#include "SystemConfig.h"

NetworkManager::NetworkManager()
    : _storageMgr(nullptr),
      _dnsRunning(false),
      _isConnected(false),
      _isApMode(false),
      _ssid(""),
      _deviceId(""),
      _connectStartTime(0),
      _isConnecting(false),
      _wifiTaskHandle(nullptr) {}

NetworkManager::~NetworkManager() {
    if (_wifiTaskHandle != nullptr) {
        vTaskDelete(_wifiTaskHandle);
        _wifiTaskHandle = nullptr;
    }
}

void NetworkManager::init(StorageManager* storageMgr) {
    _storageMgr = storageMgr;

    // Lấy Device ID từ 3 byte cuối của địa chỉ MAC
    uint8_t mac[6];
    WiFi.macAddress(mac);
    char buf[16];
    snprintf(buf, sizeof(buf), "SB-%02X%02X%02X", mac[3], mac[4], mac[5]);
    _deviceId = String(buf);
    Serial.printf("[Network] Device ID: %s | MAC: %s\n", _deviceId.c_str(), WiFi.macAddress().c_str());

    // 1. Luôn kích hoạt SoftAP & Captive Portal DNS để điện thoại luôn có thể kết nối cấu hình
    startApMode();

    // 2. Kích hoạt tên miền cục bộ mDNS (truy cập qua http://smartbox.local)
    if (MDNS.begin("smartbox")) {
        MDNS.addService("http", "tcp", 80);
        Serial.println(F("[mDNS] Đã kích hoạt: http://smartbox.local"));
    }

    // 3. Khởi tạo luồng FreeRTOS chạy độc lập trên Core 0 (hoàn toàn không block Core 1 / Bàn phím / UI)
    if (_wifiTaskHandle == nullptr) {
        xTaskCreatePinnedToCore(
            wifiTaskTrampoline,
            "wifi_bg_task",
            4096,
            this,
            1,
            &_wifiTaskHandle,
            0 // Chạy trên Core 0
        );
    }
}

void NetworkManager::wifiTaskTrampoline(void* param) {
    NetworkManager* self = static_cast<NetworkManager*>(param);
    self->wifiTaskLoop();
}

void NetworkManager::wifiTaskLoop() {
    Serial.println(F("[WiFi-Bg] Luồng WiFi chạy độc lập trên Core 0 (Không block phím bấm / giao diện)."));

    // Đợi 1 giây để hệ thống và menu ổn định sau khi vào Menu
    vTaskDelay(pdMS_TO_TICKS(1000));

    // Thử kết nối mạng đã lưu lần đầu
    tryAutoConnectSaved();

    while (true) {
        if (_isConnecting) {
            if (WiFi.status() == WL_CONNECTED) {
                _isConnected = true;
                _isConnecting = false;
                Serial.println(F("[WiFi-Bg] Kết nối thành công!"));
                Serial.printf("[WiFi-Bg] IP STA: %s | RSSI: %d dBm | mDNS: http://smartbox.local\n", 
                              WiFi.localIP().toString().c_str(), WiFi.RSSI());
            } else if (millis() - _connectStartTime > WIFI_CONNECT_TIMEOUT_MS) {
                _isConnecting = false;
                _isConnected = false;
                Serial.println(F("[WiFi-Bg] Kết nối thất bại sau timeout. Sẽ tự động kết nối lại ngầm sau 15s..."));
                // Chờ 15s trước khi thử lại ngầm
                vTaskDelay(pdMS_TO_TICKS(15000));
            }
        } else if (_isConnected) {
            if (WiFi.status() != WL_CONNECTED) {
                _isConnected = false;
                Serial.println(F("[WiFi-Bg] Mất kết nối WiFi! Sẽ kết nối lại ngầm..."));
                vTaskDelay(pdMS_TO_TICKS(5000));
            }
        } else {
            // Khi chưa có mạng: Thử kết nối lại ngầm định kỳ mỗi 15 giây
            static unsigned long lastAutoRetry = 0;
            if (millis() - lastAutoRetry >= 15000UL) {
                lastAutoRetry = millis();
                if (_storageMgr) {
                    tryAutoConnectSaved();
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

void NetworkManager::tryAutoConnectSaved() {
    if (!_storageMgr) {
        startApMode();
        return;
    }

    auto savedList = _storageMgr->getSavedWifiList();
    if (savedList.empty()) {
        return;
    }

    // Nếu chỉ có 1 mạng đã lưu: kết nối thẳng ngay, không cần scan tốn thời gian
    if (savedList.size() == 1) {
        Serial.printf("[WiFi-Bg] Thử kết nối mạng đã lưu duy nhất: \"%s\"...\n", savedList[0].ssid.c_str());
        connectWiFi(savedList[0].ssid, savedList[0].pass);
        return;
    }

    // Nếu có nhiều mạng đã lưu: thử mạng gần nhất lưu trong NVS
    String fallbackSsid = "", fallbackPass = "";
    if (_storageMgr->loadWiFiConfig(fallbackSsid, fallbackPass) && fallbackSsid.length() > 0) {
        Serial.printf("[WiFi-Bg] Thử mạng đã lưu gần nhất: \"%s\"...\n", fallbackSsid.c_str());
        connectWiFi(fallbackSsid, fallbackPass);
    } else {
        connectWiFi(savedList[0].ssid, savedList[0].pass);
    }
}

bool NetworkManager::connectSaved(const String& ssid) {
    if (!_storageMgr) return false;
    String pass = "";
    if (_storageMgr->getWifiPassword(ssid.c_str(), pass)) {
        connectWiFi(ssid, pass);
        return true;
    }
    return false;
}

void NetworkManager::connectWiFi(const String& ssid, const String& pass) {
    _ssid = ssid;
    _isConnecting = true;
    _isConnected = false;
    _connectStartTime = millis();

    Serial.printf("[WiFi-Bg] Đang kết nối ngầm tới \"%s\"...\n", ssid.c_str());
    WiFi.mode(WIFI_AP_STA);
    WiFi.begin(ssid.c_str(), pass.c_str());
}

void NetworkManager::startApMode() {
    _isApMode = true;
    String apSsid = "SmartBox-Config-" + _deviceId;

    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(apSsid.c_str());

    // Cấu hình DNS Server port 53: chuyển hướng mọi tên miền bất kỳ về địa chỉ IP của ESP
    _dnsServer.stop();
    _dnsServer.start(53, "*", WiFi.softAPIP());
    _dnsRunning = true;

    Serial.printf("[WiFi] Đã kích hoạt SoftAP: \"%s\"\n", apSsid.c_str());
    Serial.printf("[WiFi] Địa chỉ IP: %s (Hỗ trợ Captive Portal tự mở trang cấu hình)\n", WiFi.softAPIP().toString().c_str());
}

void NetworkManager::update() {
    if (_dnsRunning) {
        _dnsServer.processNextRequest();
    }
}

bool NetworkManager::isConnected() const {
    return _isConnected;
}

bool NetworkManager::isApMode() const {
    return _isApMode;
}

String NetworkManager::getIP() const {
    if (_isConnected) {
        return WiFi.localIP().toString();
    }
    return WiFi.softAPIP().toString();
}

int8_t NetworkManager::getRSSI() const {
    if (_isConnected) {
        return WiFi.RSSI();
    }
    return 0;
}

String NetworkManager::getSSID() const {
    return _ssid;
}

String NetworkManager::getDeviceId() const {
    return _deviceId;
}
