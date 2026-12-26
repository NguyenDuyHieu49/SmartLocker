#include "MqttService.h"
#include "NetworkConfig.h"
#include "SystemConfig.h"
#include "../devices/DeviceManager.h"
#include "../display/SceneManager.h"
#include "../storage/StorageManager.h"
#include "NetworkManager.h"
#include <ArduinoJson.h>
#include <time.h>

static MqttService* s_mqttInstance = nullptr;

static void mqttCallbackThunk(char* topic, byte* payload, unsigned int length) {
    if (s_mqttInstance) {
        s_mqttInstance->onMessage(topic, payload, length);
    }
}

MqttService::MqttService()
    : _deviceManager(nullptr),
      _sceneManager(nullptr),
      _networkManager(nullptr),
      _storageManager(nullptr),
      _wifiClient(),
      _mqttClient(_wifiClient),
      _broker(MQTT_BROKER),
      _port(MQTT_PORT),
      _user(MQTT_USER),
      _pass(MQTT_PASS),
      _deviceId(DEVICE_ID),
      _lastConnectAttempt(0),
      _lastHeartbeat(0),
      _lastStatusReport(0),
      _lastSwitchScan(0),
      _doorStatesInitialized(false) {
    for (int i = 0; i < 5; ++i) _lastDoorStates[i] = false;
}

void MqttService::init(DeviceManager* deviceManager, SceneManager* sceneManager, NetworkManager* networkManager, StorageManager* storageManager) {
    _deviceManager = deviceManager;
    _sceneManager = sceneManager;
    _networkManager = networkManager;
    _storageManager = storageManager;

    _broker = MQTT_BROKER;
    _port = MQTT_PORT;
    _user = MQTT_USER;
    _pass = MQTT_PASS;
    _deviceId = DEVICE_ID;

    if (_storageManager) {
        String sBroker, sUser, sPass, sDevId;
        int sPort = 0;
        if (_storageManager->loadMqttConfig(sBroker, sPort, sUser, sPass, sDevId)) {
            _broker = sBroker;
            _port = sPort;
            _user = sUser;
            _pass = sPass;
            if (sDevId.length() > 0) _deviceId = sDevId;
            Serial.printf("[MQTT] Tải cấu hình từ NVS Flash: Broker: %s:%d, DeviceID: %s\n",
                          _broker.c_str(), _port, _deviceId.c_str());
        }
    }

    s_mqttInstance = this;
    _mqttClient.setServer(_broker.c_str(), _port);
    _mqttClient.setBufferSize(MQTT_BUFFER_SIZE);
    _mqttClient.setCallback(mqttCallbackThunk);

    Serial.printf("[MQTT] Đã khởi tạo MqttService (Broker: %s:%d, DeviceID: %s)\n",
                  _broker.c_str(), _port, _deviceId.c_str());
}

void MqttService::updateConfig(const char* broker, int port, const char* user, const char* pass, const char* deviceId) {
    _broker = broker ? broker : "";
    _port = port > 0 ? port : 1883;
    _user = user ? user : "";
    _pass = pass ? pass : "";
    if (deviceId && strlen(deviceId) > 0) {
        _deviceId = deviceId;
    }

    Serial.printf("[MQTT] Áp dụng cấu hình MQTT mới: %s:%d (ID: %s)\n",
                  _broker.c_str(), _port, _deviceId.c_str());

    if (_mqttClient.connected()) {
        _mqttClient.disconnect();
    }
    _mqttClient.setServer(_broker.c_str(), _port);
    _lastConnectAttempt = 0;
}

String MqttService::getTopic(const char* suffix) const {
    return String("smartbox/") + _deviceId + "/" + suffix;
}

bool MqttService::isConnected() {
    return _mqttClient.connected();
}

void MqttService::connect() {
    if (WiFi.status() != WL_CONNECTED || _mqttClient.connected()) return;

    unsigned long now = millis();
    if (now - _lastConnectAttempt < MQTT_RETRY_MS) return;
    _lastConnectAttempt = now;

    String clientId = String(MQTT_CLIENT_ID) + "_" + _deviceId;
    String lwtTopic = getTopic("status/availability");

    Serial.printf("[MQTT] Đang kết nối broker '%s:%d' (Client: %s)...\n",
                  _broker.c_str(), _port, clientId.c_str());

    bool ok = false;
    if (_user.length() > 0) {
        ok = _mqttClient.connect(clientId.c_str(), _user.c_str(), _pass.c_str(),
                                 lwtTopic.c_str(), 1, true, "offline");
    } else {
        ok = _mqttClient.connect(clientId.c_str(), lwtTopic.c_str(), 1, true, "offline");
    }

    if (ok) {
        Serial.println(F("[MQTT] >> KẾT NỐI BROKER THÀNH CÔNG! <<"));
        _mqttClient.publish(lwtTopic.c_str(), "online", true);

        // Đăng ký nhận lệnh từ server
        _mqttClient.subscribe(getTopic("cmd/ui").c_str(), 1);
        _mqttClient.subscribe(getTopic("cmd/unlock").c_str(), 1);
        _mqttClient.subscribe(getTopic("cmd/reboot").c_str(), 1);
        _mqttClient.subscribe(getTopic("cmd/request_status").c_str(), 0);
        _mqttClient.subscribe(getTopic("cmd/config").c_str(), 1);

        publishBoxesStatus();
        publishHeartbeat();
    } else {
        Serial.printf("[MQTT] Kết nối thất bại, rc=%d. Thử lại sau %ums\n",
                      _mqttClient.state(), MQTT_RETRY_MS);
    }
}

void MqttService::update() {
    connect();
    _mqttClient.loop();

    unsigned long now = millis();

    // 1. Quét cảm biến cửa mỗi 50ms để phát hiện đóng/mở lập tức
    if (_deviceManager && (now - _lastSwitchScan >= 50UL)) {
        _lastSwitchScan = now;
        for (uint8_t i = 0; i < TOTAL_BOXES; ++i) {
            bool closed = _deviceManager->getLimitSwitchDriver().isClosed(i);
            if (!_doorStatesInitialized || (closed != _lastDoorStates[i])) {
                _lastDoorStates[i] = closed;
                if (_doorStatesInitialized) {
                    publishDoorEvent(i, closed);
                }
            }
        }
        _doorStatesInitialized = true;
    }

    // 2. Gửi heartbeat định kỳ 60s và status theo STATUS_REPORT_INTERVAL_MS
    if (_mqttClient.connected()) {
        if (now - _lastHeartbeat >= 60000UL) {
            _lastHeartbeat = now;
            publishHeartbeat();
        }
        if (now - _lastStatusReport >= STATUS_REPORT_INTERVAL_MS) {
            _lastStatusReport = now;
            // LWT "offline" của phiên cũ có thể tới broker sau khi đã kết nối lại -> gửi lại để ghi đè
            _mqttClient.publish(getTopic("status/availability").c_str(), "online", true);
            publishBoxesStatus();
        }
    }
}

void MqttService::onMessage(char* topic, byte* payload, unsigned int length) {
    char jsonBuf[length + 1];
    memcpy(jsonBuf, payload, length);
    jsonBuf[length] = '\0';

    Serial.printf("[MQTT] Nhận message topic '%s': %s\n", topic, jsonBuf);

    if (String(topic) == getTopic("cmd/ui")) {
        handleUiCommand(jsonBuf);
    } else if (String(topic) == getTopic("cmd/unlock")) {
        handleUnlockCommand(jsonBuf);
    } else if (String(topic) == getTopic("cmd/reboot")) {
        handleRebootCommand(jsonBuf);
    } else if (String(topic) == getTopic("cmd/request_status")) {
        publishBoxesStatus();
    } else if (String(topic) == getTopic("cmd/config")) {
        handleConfigCommand(jsonBuf);
    }
}

void MqttService::handleUiCommand(const char* jsonStr) {
    if (!_sceneManager) return;
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, jsonStr);
    if (err) {
        Serial.printf("[MQTT] Lỗi parse JSON cmd/ui: %s\n", err.c_str());
        return;
    }

    const char* screen = doc["screen"] | "";
    Serial.printf("[MQTT] Lệnh Server đổi màn hình UI: '%s'\n", screen);

    if (strcmp(screen, "idle") == 0) {
        _sceneManager->switchTo(SceneId::IDLE);
    } 
    else if (strcmp(screen, "main_menu") == 0) {
        _sceneManager->switchTo(SceneId::MAIN_MENU);
    }
    else if (strcmp(screen, "box_select") == 0) {
        _sceneManager->switchTo(SceneId::BOX_SELECT);
    }
    else if (strcmp(screen, "enter_phone") == 0) {
        int box = doc["available_box"] | doc["box"] | -1;
        if (box >= 0) {
            _sceneManager->getRentOrder().assignedBox = box;
        }
        _sceneManager->getSceneLoading().onBoxAvailableResult(true, box);
    }
    else if (strcmp(screen, "enter_otp") == 0) {
        _sceneManager->getSceneKeypad().setMode(KeypadMode::ENTER_PICKUP_OTP);
        _sceneManager->switchTo(SceneId::KEYPAD);
    }
    else if (strcmp(screen, "payment") == 0) {
        uint32_t amount = doc["amount_vnd"] | doc["amount"] | 0;
        if (amount > 0) _sceneManager->getRentOrder().price = amount;
        int days = doc["days"] | 0;
        if (days > 0) _sceneManager->getRentOrder().days = days;
        const char* qr = doc["qr_code"] | "";
        if (strlen(qr) > 0) {
            strncpy(_sceneManager->getRentOrder().qrCode, qr, sizeof(_sceneManager->getRentOrder().qrCode) - 1);
            _sceneManager->getRentOrder().qrCode[sizeof(_sceneManager->getRentOrder().qrCode) - 1] = '\0';
        }
        const char* orderCode = doc["order_code"] | "";
        if (strlen(orderCode) > 0) {
            strncpy(_sceneManager->getRentOrder().orderCode, orderCode, sizeof(_sceneManager->getRentOrder().orderCode) - 1);
            _sceneManager->getRentOrder().orderCode[sizeof(_sceneManager->getRentOrder().orderCode) - 1] = '\0';
        }
        _sceneManager->switchTo(SceneId::PAYMENT);
    }
    else if (strcmp(screen, "door_guide") == 0) {
        const char* modeStr = doc["mode"] | "deposit";
        int box = doc["box"] | 0;
        bool autoOpen = doc["auto_open"] | false;
        SceneDoorGuide::Mode mode = (strcmp(modeStr, "pickup") == 0) 
                                    ? SceneDoorGuide::Mode::PICKUP 
                                    : SceneDoorGuide::Mode::SENDING;
        _sceneManager->getSceneDoorGuide().setMode(mode);
        _sceneManager->getSceneDoorGuide().setBoxIndex(box);
        _sceneManager->getSceneDoorGuide().setAutoOpen(autoOpen);
        _sceneManager->switchTo(SceneId::DOOR_GUIDE);
    }
    else if (strcmp(screen, "result") == 0) {
        const char* otp = doc["otp"] | "";
        int box = doc["box"] | 0;
        if (strlen(otp) > 0) {
            strncpy(_sceneManager->getRentOrder().otp, otp, sizeof(_sceneManager->getRentOrder().otp) - 1);
        }
        _sceneManager->getRentOrder().assignedBox = box;
        _sceneManager->switchTo(SceneId::RESULT);
    }
    else if (strcmp(screen, "overdue") == 0) {
        int days = doc["overdue_days"] | doc["days"] | 1;
        int rate = doc["daily_rate"] | 3000;
        int box = doc["box"] | 1;
        _sceneManager->getSceneOverdue().setOverdue(days, rate, box);
        _sceneManager->switchTo(SceneId::OVERDUE);
    }
    else if (strcmp(screen, "loading") == 0) {
        const char* lMode = doc["loading_mode"] | "create_order";
        if (strcmp(lMode, "check_box") == 0) {
            _sceneManager->getSceneLoading().setMode(LoadingMode::CHECK_BOX);
        } else if (strcmp(lMode, "verify_otp") == 0) {
            _sceneManager->getSceneLoading().setMode(LoadingMode::VERIFY_OTP);
        } else {
            _sceneManager->getSceneLoading().setMode(LoadingMode::CREATE_ORDER);
        }
        _sceneManager->switchTo(SceneId::LOADING);
    }
    else if (strcmp(screen, "alert") == 0) {
        const char* title = doc["title"] | "THÔNG BÁO";
        const char* msg = doc["message"] | "";
        Serial.printf("[MQTT] Cảnh báo: %s - %s\n", title, msg);
        if (_sceneManager) {
            _sceneManager->getSceneLoading().showError(title, msg);
        }
    }
    else if (strcmp(screen, "box_available") == 0) {
        bool available = doc["available"] | false;
        int box = doc["box"] | -1;
        _sceneManager->getSceneLoading().onBoxAvailableResult(available, box);
    }
    else if (strcmp(screen, "no_box") == 0) {
        _sceneManager->getSceneLoading().onBoxAvailableResult(false, -1);
    }
}

void MqttService::handleUnlockCommand(const char* jsonStr) {
    if (!_deviceManager) return;
    JsonDocument doc;
    if (deserializeJson(doc, jsonStr)) return;

    int box = doc["box"] | -1;
    const char* requestId = doc["request_id"] | "";

    if (box < 0 || box >= TOTAL_BOXES) {
        publishUnlockResult(box, requestId, false, "invalid_box");
        return;
    }

    Serial.printf("[MQTT] Lệnh mở khóa servo ngăn #%d (request_id: %s)\n", box + 1, requestId);
    _deviceManager->getServoDriver().unlock(box);
    delay(400);
    _deviceManager->getServoDriver().lock(box, false);
    _deviceManager->getLimitSwitchDriver().assumeOpened(box);
    _deviceManager->getBuzzerDriver().beep(150);
    bool ok = _deviceManager->getServoDriver().isReady();

    publishUnlockResult(box, requestId, ok, ok ? nullptr : "servo_fault");
}

void MqttService::handleRebootCommand(const char* jsonStr) {
    JsonDocument doc;
    deserializeJson(doc, jsonStr);
    const char* requestId = doc["request_id"] | "";

    JsonDocument ack;
    ack["request_id"] = requestId;
    ack["reboot_in_ms"] = 1000;
    String payload;
    serializeJson(ack, payload);
    _mqttClient.publish(getTopic("evt/reboot_ack").c_str(), payload.c_str());

    delay(1000);
    ESP.restart();
}

void MqttService::handleConfigCommand(const char* jsonStr) {
    if (!_storageManager) return;
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, jsonStr);
    if (err) {
        Serial.printf("[MQTT] Lỗi parse JSON cmd/config: %s\n", err.c_str());
        return;
    }

    auto parseBoxConfig = [this](JsonObject obj, int defaultBox = -1) {
        int b = obj["box"] | defaultBox;
        if (b < 0 || b >= TOTAL_BOXES) return;
        BoxPricingConfig cfg;
        _storageManager->loadBoxPricingConfig(b, cfg);
        if (!obj["size"].isNull()) {
            const char* sz = obj["size"] | "S";
            strncpy(cfg.size, sz, sizeof(cfg.size) - 1);
            cfg.size[sizeof(cfg.size) - 1] = '\0';
        }
        if (!obj["dimensions"].isNull()) {
            const char* dim = obj["dimensions"] | "10x10x10";
            strncpy(cfg.dimensions, dim, sizeof(cfg.dimensions) - 1);
            cfg.dimensions[sizeof(cfg.dimensions) - 1] = '\0';
        }
        if (!obj["base_price"].isNull()) {
            cfg.basePrice = obj["base_price"] | cfg.basePrice;
        } else if (!obj["tier1_price"].isNull()) {
            cfg.basePrice = obj["tier1_price"] | cfg.basePrice;
        }
        if (!obj["overdue_price_per_day"].isNull()) {
            cfg.overduePricePerDay = obj["overdue_price_per_day"] | cfg.overduePricePerDay;
        } else if (!obj["tier3_price_per_day"].isNull()) {
            cfg.overduePricePerDay = obj["tier3_price_per_day"] | cfg.overduePricePerDay;
        }
        if (!obj["max_overdue_days"].isNull()) cfg.maxOverdueDays = obj["max_overdue_days"] | cfg.maxOverdueDays;

        _storageManager->saveBoxPricingConfig(b, cfg);
        Serial.printf("[MQTT] Đã cập nhật cấu hình ngăn %d: %s, %s, Giá ngày đầu=%uu, Phí từ ngày 2=%uu/d, maxOverdue=%ud\n",
                      b + 1, cfg.size, cfg.dimensions, cfg.basePrice,
                      cfg.overduePricePerDay, cfg.maxOverdueDays);
    };

    if (doc["boxes"].is<JsonArray>()) {
        for (JsonObject bObj : doc["boxes"].as<JsonArray>()) {
            parseBoxConfig(bObj);
        }
    } else {
        parseBoxConfig(doc.as<JsonObject>());
    }
}


void MqttService::publishBoxesStatus() {
    if (!_mqttClient.connected() || !_deviceManager) return;
    JsonDocument doc;
    doc["device_id"] = _deviceId;
    doc["timestamp"] = (uint32_t)time(nullptr);
    JsonArray boxes = doc["boxes"].to<JsonArray>();

    for (uint8_t i = 0; i < TOTAL_BOXES; ++i) {
        JsonObject item = boxes.add<JsonObject>();
        item["box"] = i;
        item["size"] = getHardwareBoxSize(i);
        item["occupied"] = false;
        item["door_closed"] = _deviceManager->getLimitSwitchDriver().isClosed(i);
    }
    String out;
    serializeJson(doc, out);
    _mqttClient.publish(getTopic("status/boxes").c_str(), out.c_str(), true);
}

void MqttService::publishDoorEvent(uint8_t boxIndex, bool isClosed) {
    if (!_mqttClient.connected()) return;
    JsonDocument doc;
    doc["box"] = boxIndex;
    doc["door_closed"] = isClosed;
    doc["timestamp"] = (uint32_t)time(nullptr);
    String out;
    serializeJson(doc, out);
    _mqttClient.publish(getTopic("evt/door").c_str(), out.c_str(), false);
    publishBoxesStatus();
}

void MqttService::publishKeypadAction(const char* action, const char* value, const char* extra) {
    if (!_mqttClient.connected()) return;
    JsonDocument doc;
    doc["action"] = action;
    doc["value"] = value;
    if (extra && strlen(extra) > 0) {
        doc["extra"] = extra;
    }
    doc["timestamp"] = (uint32_t)time(nullptr);
    String out;
    serializeJson(doc, out);
    _mqttClient.publish(getTopic("evt/keypad").c_str(), out.c_str(), false);
}

void MqttService::publishDepositPhone(const char* phone, const char* size, int days) {
    if (!_mqttClient.connected()) return;
    JsonDocument doc;
    doc["action"] = "deposit_phone";
    doc["value"] = phone;
    doc["extra"] = size;
    doc["days"] = days;
    doc["timestamp"] = (uint32_t)time(nullptr);
    String out;
    serializeJson(doc, out);
    _mqttClient.publish(getTopic("evt/keypad").c_str(), out.c_str(), false);
}

void MqttService::publishConfirmFinish(const char* action, uint8_t boxIndex) {
    if (!_mqttClient.connected()) return;
    JsonDocument doc;
    doc["action"] = action;
    doc["box"] = boxIndex;
    doc["timestamp"] = (uint32_t)time(nullptr);
    String out;
    serializeJson(doc, out);
    _mqttClient.publish(getTopic("evt/confirm_finish").c_str(), out.c_str(), false);
}

void MqttService::publishUnlockResult(uint8_t boxIndex, const char* requestId, bool success, const char* error) {
    if (!_mqttClient.connected()) return;
    JsonDocument doc;
    doc["box"] = boxIndex;
    doc["request_id"] = requestId;
    doc["success"] = success;
    if (error) {
        doc["error"] = error;
    } else {
        doc["error"] = nullptr;
    }
    String out;
    serializeJson(doc, out);
    _mqttClient.publish(getTopic("evt/unlock_result").c_str(), out.c_str(), false);
}

void MqttService::publishHeartbeat() {
    if (!_mqttClient.connected()) return;
    JsonDocument doc;
    doc["device_id"] = _deviceId;
    doc["uptime_s"] = millis() / 1000UL;
    doc["wifi_rssi"] = WiFi.RSSI();
    doc["free_heap"] = ESP.getFreeHeap();
    doc["timestamp"] = (uint32_t)time(nullptr);
    String out;
    serializeJson(doc, out);
    _mqttClient.publish(getTopic("status/heartbeat").c_str(), out.c_str(), true);
}
