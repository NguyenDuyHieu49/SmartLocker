#include "StorageManager.h"

namespace {

constexpr size_t MAX_LEGACY_BOX_CONFIG_SIZE = 128;

void setDefaultBoxPricingConfig(uint8_t boxIndex, BoxPricingConfig& cfg) {
    cfg = BoxPricingConfig{};

    if (boxIndex == 2) {
        strncpy(cfg.size, "M", sizeof(cfg.size) - 1);
        strncpy(cfg.dimensions, "20x10x10", sizeof(cfg.dimensions) - 1);
    } else if (boxIndex == 3) {
        strncpy(cfg.size, "L", sizeof(cfg.size) - 1);
        strncpy(cfg.dimensions, "30x10x10", sizeof(cfg.dimensions) - 1);
    }

    cfg.size[sizeof(cfg.size) - 1] = '\0';
    cfg.dimensions[sizeof(cfg.dimensions) - 1] = '\0';
}

}  // namespace

StorageManager::StorageManager() {
    // pseudo
}

bool StorageManager::init() {
    bool ok = _prefs.begin("smartbox", false);
    if (ok) {
        // Tự động dọn dẹp toàn bộ key trạng thái tủ cũ nếu từng lưu vào Flash NVS
        for (uint8_t i = 0; i < TOTAL_BOXES; ++i) {
            char key[16];
            snprintf(key, sizeof(key), "box_%u", i);
            if (_prefs.isKey(key)) {
                _prefs.remove(key);
                Serial.printf("[Storage] Đã dọn dẹp key trạng thái cũ '%s' khỏi Flash NVS.\n", key);
            }
        }
    }
    return ok;
}

#include <ArduinoJson.h>

bool StorageManager::saveWiFiConfig(const char* ssid, const char* pass) {
    return addOrUpdateWifi(ssid, pass);
}

bool StorageManager::loadWiFiConfig(String& ssid, String& pass) {
    ssid = _prefs.getString("wifi_ssid", "");
    pass = _prefs.getString("wifi_pass", "");
    if (ssid.length() > 0) return true;

    auto list = getSavedWifiList();
    if (!list.empty()) {
        ssid = list.back().ssid;
        pass = list.back().pass;
        return true;
    }
    return false;
}

std::vector<SavedWifi> StorageManager::getSavedWifiList() {
    std::vector<SavedWifi> list;
    String json = _prefs.getString("wf_list", "[]");
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, json);
    if (!err && doc.is<JsonArray>()) {
        for (JsonObject obj : doc.as<JsonArray>()) {
            SavedWifi item;
            item.ssid = obj["ssid"].as<String>();
            item.pass = obj["pass"].as<String>();
            if (item.ssid.length() > 0) {
                list.push_back(item);
            }
        }
    }
    return list;
}

bool StorageManager::addOrUpdateWifi(const char* ssid, const char* pass) {
    if (!ssid || strlen(ssid) == 0) return false;
    auto list = getSavedWifiList();

    bool found = false;
    for (auto& item : list) {
        if (item.ssid.equalsIgnoreCase(ssid)) {
            item.pass = pass ? pass : "";
            found = true;
            break;
        }
    }

    if (!found) {
        // Tối đa lưu 8 mạng, nếu vượt quá thì xoá mạng cũ nhất
        if (list.size() >= 8) {
            list.erase(list.begin());
        }
        SavedWifi item;
        item.ssid = ssid;
        item.pass = pass ? pass : "";
        list.push_back(item);
    }

    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (const auto& item : list) {
        JsonObject obj = arr.add<JsonObject>();
        obj["ssid"] = item.ssid;
        obj["pass"] = item.pass;
    }

    String json;
    serializeJson(doc, json);
    _prefs.putString("wf_list", json);
    _prefs.putString("wifi_ssid", ssid);
    _prefs.putString("wifi_pass", pass ? pass : "");
    return true;
}

bool StorageManager::removeWifi(const char* ssid) {
    if (!ssid || strlen(ssid) == 0) return false;
    auto list = getSavedWifiList();
    bool removed = false;

    for (auto it = list.begin(); it != list.end(); ++it) {
        if (it->ssid.equalsIgnoreCase(ssid)) {
            list.erase(it);
            removed = true;
            break;
        }
    }

    if (!removed) return false;

    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (const auto& item : list) {
        JsonObject obj = arr.add<JsonObject>();
        obj["ssid"] = item.ssid;
        obj["pass"] = item.pass;
    }

    String json;
    serializeJson(doc, json);
    _prefs.putString("wf_list", json);

    // Nếu mạng vừa xoá trùng mạng hiện tại, xoá luôn cache active
    String curSsid = _prefs.getString("wifi_ssid", "");
    if (curSsid.equalsIgnoreCase(ssid)) {
        if (!list.empty()) {
            _prefs.putString("wifi_ssid", list.back().ssid);
            _prefs.putString("wifi_pass", list.back().pass);
        } else {
            _prefs.remove("wifi_ssid");
            _prefs.remove("wifi_pass");
        }
    }
    return true;
}

bool StorageManager::getWifiPassword(const char* ssid, String& outPass) {
    if (!ssid) return false;
    auto list = getSavedWifiList();
    for (const auto& item : list) {
        if (item.ssid.equalsIgnoreCase(ssid)) {
            outPass = item.pass;
            return true;
        }
    }
    return false;
}

bool StorageManager::saveServoCalib(uint8_t channel, int lockAngle, int unlockAngle) {
    char keyLock[16], keyUnlock[16];
    snprintf(keyLock, sizeof(keyLock), "sv_l_%u", channel);
    snprintf(keyUnlock, sizeof(keyUnlock), "sv_u_%u", channel);
    _prefs.putInt(keyLock, lockAngle);
    _prefs.putInt(keyUnlock, unlockAngle);
    return true;
}

bool StorageManager::loadServoCalib(uint8_t channel, int& lockAngle, int& unlockAngle) {
    char keyLock[16], keyUnlock[16];
    snprintf(keyLock, sizeof(keyLock), "sv_l_%u", channel);
    snprintf(keyUnlock, sizeof(keyUnlock), "sv_u_%u", channel);
    lockAngle = _prefs.getInt(keyLock, SERVO_LOCKED_ANGLE);
    unlockAngle = _prefs.getInt(keyUnlock, SERVO_UNLOCKED_ANGLE);
    return true;
}

bool StorageManager::saveMqttConfig(const char* broker, int port, const char* user, const char* pass, const char* deviceId) {
    _prefs.putString("mq_host", broker ? broker : "");
    _prefs.putInt("mq_port", port);
    _prefs.putString("mq_user", user ? user : "");
    _prefs.putString("mq_pass", pass ? pass : "");
    _prefs.putString("mq_dev", deviceId ? deviceId : "");
    return true;
}

bool StorageManager::loadMqttConfig(String& broker, int& port, String& user, String& pass, String& deviceId) {
    broker = _prefs.getString("mq_host", "");
    port = _prefs.getInt("mq_port", 0);
    user = _prefs.getString("mq_user", "");
    pass = _prefs.getString("mq_pass", "");
    deviceId = _prefs.getString("mq_dev", "");
    return (broker.length() > 0 && port > 0);
}

bool StorageManager::saveBoxRecord(uint8_t boxIndex, const BoxRecord& record) {
    // ESP32 chỉ lưu cấu hình tủ (WiFi, góc Servo), KHÔNG lưu trạng thái tủ vào Flash NVS
    return true;
}

bool StorageManager::loadBoxRecord(uint8_t boxIndex, BoxRecord& record) {
    record.boxIndex = boxIndex;
    record.isOccupied = false;
    record.isSuspended = false;
    record.orderStatus = 0;
    record.recipientPhone[0] = '\0';
    record.pickupOtp[0] = '\0';
    record.storedTimestamp = 0;
    return false;
}

bool StorageManager::clearBoxRecord(uint8_t boxIndex) {
    char key[16];
    snprintf(key, sizeof(key), "box_%u", boxIndex);
    if (_prefs.isKey(key)) {
        _prefs.remove(key);
    }
    return true;
}

bool StorageManager::isBoxOccupied(uint8_t boxIndex) {
    // Không theo dõi trạng thái cục bộ; Server quản lý qua mạng
    return false;
}

bool StorageManager::isBoxSuspended(uint8_t boxIndex) {
    return false;
}

int StorageManager::getAvailableBoxCount() {
    // Trả về toàn bộ số ngăn tủ phần cứng hỗ trợ
    return TOTAL_RENTAL_BOXES;
}

int StorageManager::findAvailableBoxForSize(int sizeIndex) {
    // Phần cứng chuẩn: Ngăn 1 (idx 0): S, Ngăn 2 (idx 1): S, Ngăn 3 (idx 2): M, Ngăn 4 (idx 3): S
    // Kênh 5 (idx 4) là Cửa Kỹ Thuật
    // sizeIndex: 0 = Bé (S), 1 = Vừa (M), 2 = Lớn (L)
    if (sizeIndex == 0) return 0; // Cỡ S: có các ngăn 0, 1, 3 -> ưu tiên Ngăn 1 (idx 0)
    if (sizeIndex == 1) return 2; // Cỡ M: Ngăn 3 (idx 2)
    return -1; // Cỡ L: Phần cứng chỉ có cỡ S và M (không có L)
}

bool StorageManager::saveOfflineEvent(const char* eventJson) {
    // pseudo: lưu sự kiện vào Flash khi mất kết nối mạng WiFi/MQTT
    return true;
}

bool StorageManager::hasOfflineEvents() {
    // pseudo: kiểm tra xem có sự kiện ngoại tuyến nào đang chờ gửi lên server không
    return false;
}

String StorageManager::popOfflineEvent() {
    // pseudo: lấy sự kiện cũ nhất ra để gửi lên server khi có mạng lại
    return "";
}

bool StorageManager::saveBoxPricingConfig(uint8_t boxIndex, const BoxPricingConfig& cfg) {
    if (boxIndex >= TOTAL_BOXES) return false;
    char key[16];
    snprintf(key, sizeof(key), "bcfg_%u", boxIndex);
    return _prefs.putBytes(key, &cfg, sizeof(BoxPricingConfig)) == sizeof(BoxPricingConfig);
}

bool StorageManager::loadBoxPricingConfig(uint8_t boxIndex, BoxPricingConfig& cfg) {
    if (boxIndex >= TOTAL_BOXES) return false;

    char key[16];
    snprintf(key, sizeof(key), "bcfg_%u", boxIndex);

    if (!_prefs.isKey(key)) {
        setDefaultBoxPricingConfig(boxIndex, cfg);
        return true;
    }

    const size_t storedSize = _prefs.getBytesLength(key);
    if (storedSize != sizeof(BoxPricingConfig)) {
        // Không đọc trực tiếp blob cũ vào struct mới vì có thể gây tràn bộ đệm.
        // Luôn chuẩn bị cấu hình mặc định để thiết bị vẫn hoạt động an toàn.
        setDefaultBoxPricingConfig(boxIndex, cfg);

        if (storedSize == 0 || storedSize > MAX_LEGACY_BOX_CONFIG_SIZE) {
            Serial.printf(
                "[Storage] Cấu hình '%s' có kích thước không hợp lệ (%u byte); "
                "giữ nguyên dữ liệu cũ và dùng mặc định trong RAM.\n",
                key, static_cast<unsigned>(storedSize));
            return true;
        }

        uint8_t legacyData[MAX_LEGACY_BOX_CONFIG_SIZE];
        if (_prefs.getBytes(key, legacyData, storedSize) != storedSize) {
            Serial.printf(
                "[Storage] Không thể đọc cấu hình cũ '%s'; giữ nguyên dữ liệu "
                "và dùng mặc định trong RAM.\n",
                key);
            return true;
        }

        char backupKey[16];
        snprintf(backupKey, sizeof(backupKey), "bcfg_old_%u", boxIndex);

        bool backupReady = false;
        if (!_prefs.isKey(backupKey)) {
            backupReady =
                _prefs.putBytes(backupKey, legacyData, storedSize) == storedSize;
        } else if (_prefs.getBytesLength(backupKey) == storedSize) {
            uint8_t backupData[MAX_LEGACY_BOX_CONFIG_SIZE];
            backupReady =
                _prefs.getBytes(backupKey, backupData, storedSize) == storedSize &&
                memcmp(legacyData, backupData, storedSize) == 0;
        }

        if (!backupReady) {
            Serial.printf(
                "[Storage] Không thể sao lưu '%s'; không ghi đè dữ liệu cũ và "
                "dùng mặc định trong RAM.\n",
                key);
            return true;
        }

        if (_prefs.putBytes(key, &cfg, sizeof(BoxPricingConfig)) !=
            sizeof(BoxPricingConfig)) {
            Serial.printf(
                "[Storage] Không thể chuyển đổi '%s'; bản sao cũ vẫn nằm tại "
                "'%s'.\n",
                key, backupKey);
            return false;
        }

        Serial.printf(
            "[Storage] Đã chuyển đổi '%s' từ %u xuống %u byte; bản cũ được "
            "giữ tại '%s'.\n",
            key, static_cast<unsigned>(storedSize),
            static_cast<unsigned>(sizeof(BoxPricingConfig)), backupKey);
        return true;
    }

    return _prefs.getBytes(key, &cfg, sizeof(BoxPricingConfig)) == sizeof(BoxPricingConfig);
}

