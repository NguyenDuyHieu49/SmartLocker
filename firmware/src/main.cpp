#include <Arduino.h>
#include "devices/DeviceManager.h"
#include "storage/StorageManager.h"
#include "network/NetworkManager.h"
#include "network/WebServerService.h"
#include "network/MqttService.h"
#include "display/SceneManager.h"
#include "PinConfig.h"

// Ngắt màn hình và đèn nền cực sớm ngay khi chip ESP32 vừa nạp xong RAM
static struct EarlyMute {
    EarlyMute() {
        if (PIN_TFT_RST >= 0) {
            pinMode(PIN_TFT_RST, OUTPUT);
            digitalWrite(PIN_TFT_RST, LOW); // Reset cứng ST7789 lập tức ngắt khung hình cũ
        }
        if (PIN_TFT_BL >= 0) {
            pinMode(PIN_TFT_BL, OUTPUT);
            digitalWrite(PIN_TFT_BL, LOW);
        }
        if (PIN_BUZZER >= 0) {
            pinMode(PIN_BUZZER, OUTPUT);
            digitalWrite(PIN_BUZZER, LOW);
        }
    }
} s_earlyMute;

DeviceManager deviceManager;
StorageManager storageManager;
NetworkManager networkManager;
WebServerService webServerService;
MqttService mqttService;
SceneManager sceneManager;

void setup() {
    // 1. Khởi tạo Còi báo (Buzzer) ĐẦU TIÊN để sẵn sàng phát âm thanh nếu màn hình gặp sự cố
    deviceManager.initBuzzer();

    // 2. Khởi động màn hình và hiển thị Boot Screen NGAY LẬP TỨC ở đầu setup()
    if (PIN_TFT_BL >= 0) {
        pinMode(PIN_TFT_BL, OUTPUT);
        digitalWrite(PIN_TFT_BL, LOW);
    }
    bool displayOk = deviceManager.initDisplay(false);

    Serial.begin(115200);
    delay(100);

    if (!displayOk) {
        Serial.println(F("[LỖI] Khởi tạo màn hình TFT thất bại!"));
        deviceManager.alertDisplayError();
    }

    // 3. Chạy chu trình khởi động phần cứng và tiến trình đồ họa
    sceneManager.runBootSequence(deviceManager, storageManager, networkManager, webServerService);

    // 4. Khởi tạo dịch vụ MQTT kết nối Server điều phối
    mqttService.init(&deviceManager, &sceneManager, &networkManager, &storageManager);
    sceneManager.setMqttService(&mqttService);
    webServerService.setMqttService(&mqttService);
}

void loop() {
    // Vòng lặp duy trì đọc các ngoại vi (quét ma trận phím, debounce công tắc, còi)
    deviceManager.updateDevices();

    // Vòng lặp duy trì mạng, WebServer và dịch vụ MQTT
    networkManager.update();
    webServerService.update();
    mqttService.update();

    // Vòng lặp quản lý Scene giao diện
    sceneManager.update();

    delay(5);
}