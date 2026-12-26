#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "../storage/StorageManager.h"

class NetworkManager {
public:
    NetworkManager();
    ~NetworkManager();
    void init(StorageManager* storageMgr = nullptr);
    void update();
    
    bool isConnected() const;
    bool isApMode() const;
    String getIP() const;
    int8_t getRSSI() const;
    String getSSID() const;
    String getDeviceId() const;

    void connectWiFi(const String& ssid, const String& pass);
    bool connectSaved(const String& ssid);
    void tryAutoConnectSaved();
    void startApMode();

private:
    StorageManager* _storageMgr;
    DNSServer _dnsServer;
    bool _dnsRunning;
    volatile bool _isConnected;
    volatile bool _isApMode;
    String _ssid;
    String _deviceId;
    uint32_t _connectStartTime;
    volatile bool _isConnecting;
    TaskHandle_t _wifiTaskHandle;

    static void wifiTaskTrampoline(void* param);
    void wifiTaskLoop();
};
