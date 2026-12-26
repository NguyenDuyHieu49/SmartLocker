#pragma once
#include <Arduino.h>
#include <WebServer.h>

class NetworkManager;
class StorageManager;
class DeviceManager;
class MqttService;

class WebServerService {
public:
    WebServerService();
    void init(NetworkManager* netMgr = nullptr, 
              StorageManager* storageMgr = nullptr, 
              DeviceManager* devMgr = nullptr,
              MqttService* mqttMgr = nullptr);
    void update();
    void setMqttService(MqttService* mqttMgr) { _mqttMgr = mqttMgr; }

private:
    WebServer _server;
    NetworkManager* _netMgr;
    StorageManager* _storageMgr;
    DeviceManager* _devMgr;
    MqttService* _mqttMgr;
    uint32_t _rebootTime;
    bool _pendingReboot;

    void registerRoutes();
    bool checkAuth();
    void handlePostLogin();
    void handlePostLogout();
    void handleRoot();
    void handleGetStatus();
    void handleWifiScan();
    void handleGetSavedWifi();
    void handlePostConnectSaved();
    void handlePostDeleteSaved();
    void handlePostWifi();
    void handleGetMqtt();
    void handlePostMqtt();
    void handlePostServoCalib();
    void handlePostTechDoorOpen();
    void handlePostTechRetrieveOpen();
    void handlePostTechConfirmCleared();
    void handlePostReboot();
    void handleNotFound();
};
