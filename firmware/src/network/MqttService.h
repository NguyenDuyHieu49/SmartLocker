#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

class DeviceManager;
class SceneManager;
class NetworkManager;
class StorageManager;

class MqttService {
public:
    MqttService();
    void init(DeviceManager* deviceManager, SceneManager* sceneManager, NetworkManager* networkManager, StorageManager* storageManager = nullptr);
    void update();
    bool isConnected();
    void updateConfig(const char* broker, int port, const char* user, const char* pass, const char* deviceId);

    const String& getBroker() const { return _broker; }
    int getPort() const { return _port; }
    const String& getUser() const { return _user; }
    const String& getPass() const { return _pass; }
    const String& getDeviceId() const { return _deviceId; }

    // Phát sự kiện lên Server
    void publishDoorEvent(uint8_t boxIndex, bool isClosed);
    void publishKeypadAction(const char* action, const char* value, const char* extra = nullptr);
    void publishDepositPhone(const char* phone, const char* size, int days);
    void publishConfirmFinish(const char* action, uint8_t boxIndex);
    void publishUnlockResult(uint8_t boxIndex, const char* requestId, bool success, const char* error = nullptr);
    void publishBoxesStatus();
    void publishHeartbeat();

    void onMessage(char* topic, byte* payload, unsigned int length);

private:
    DeviceManager* _deviceManager;
    SceneManager* _sceneManager;
    NetworkManager* _networkManager;
    StorageManager* _storageManager;

    WiFiClient _wifiClient;
    PubSubClient _mqttClient;

    String _broker;
    int _port;
    String _user;
    String _pass;
    String _deviceId;

    unsigned long _lastConnectAttempt;
    unsigned long _lastHeartbeat;
    unsigned long _lastStatusReport;
    unsigned long _lastSwitchScan;

    bool _lastDoorStates[5];
    bool _doorStatesInitialized;

    void connect();
    void handleUiCommand(const char* jsonStr);
    void handleUnlockCommand(const char* jsonStr);
    void handleRebootCommand(const char* jsonStr);
    void handleConfigCommand(const char* jsonStr);
    String getTopic(const char* suffix) const;
};
