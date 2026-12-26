#include "ScenePayment.h"
#include "../../SceneManager.h"
#include "../../../devices/DeviceManager.h"
#include "../../../storage/StorageManager.h"
#include "../../../network/MqttService.h"

ScenePayment::ScenePayment() 
    : _sceneManager(nullptr), 
      _deviceManager(nullptr), 
      _enterTime(0), 
      _lastTickTime(0), 
      _secondsRemaining(900) {}

void ScenePayment::init(SceneManager* sceneManager, DeviceManager* deviceManager) {
    _sceneManager = sceneManager;
    _deviceManager = deviceManager;
}

void ScenePayment::enter() {
    Serial.println(F("\n=============================================="));
    Serial.println(F("[UI] Đang hiện màn hình Quét mã QR Thanh toán"));
    Serial.println(F("==============================================\n"));

    _enterTime = millis();
    _lastTickTime = millis();
    _secondsRemaining = 900; // 15 phút = 900 giây

    renderScreen();
}

static const uint16_t COLOR_BG  = TFT_BLACK; // 0x0000
static const uint16_t COLOR_09F = 0x04DF;    // #0099ff
static const uint16_t COLOR_TXT = TFT_WHITE; // 0xFFFF

void ScenePayment::renderScreen() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // 1. Dữ liệu chuỗi QR (từ Server gửi qua hoặc fallback)
    uint32_t price = (_sceneManager) ? _sceneManager->getRentOrder().price : 4000;
    int boxNum = (_sceneManager) ? (_sceneManager->getRentOrder().assignedBox + 1) : 1;
    const char* qrData = (_sceneManager && strlen(_sceneManager->getRentOrder().qrCode) > 0)
                         ? _sceneManager->getRentOrder().qrCode
                         : nullptr;
    char qrBuf[64];
    if (!qrData) {
        snprintf(qrBuf, sizeof(qrBuf), "VIETQR|MB|0375409205|%lu|BOX%d", (unsigned long)price, boxNum);
        qrData = qrBuf;
    }

    // 2. Vẽ mã QR phóng to TỐI ĐA (vùng 240x220px để ô QR chiếm nhiều điểm ảnh nhất có thể)
    tftDriver.drawQrCodeMaximized(qrData, 0, 0, 240, 220);

    // 3. Đường viền phân cách phía dưới
    tft.drawFastHLine(0, 220, 240, COLOR_09F);

    // 4. Khởi tạo thanh đếm ngược thời gian
    updateCountdown();
}

void ScenePayment::updateCountdown() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    // Cập nhật thanh đếm ngược gọn gàng ở đáy (y=221..240)
    tft.fillRect(0, 221, 240, 19, COLOR_BG);

    int min = _secondsRemaining / 60;
    int sec = _secondsRemaining % 60;
    char btnBuf[48];
    snprintf(btnBuf, sizeof(btnBuf), "Hết hạn: %02d:%02d  [C] Hủy", min, sec);
    tftDriver.drawStringVN(btnBuf, 120, 230, COLOR_09F, COLOR_BG, MC_DATUM);
}

void ScenePayment::update() {
    unsigned long now = millis();

    // 1. Cập nhật đếm ngược mỗi giây (1000ms)
    if (now - _lastTickTime >= 1000UL) {
        _lastTickTime = now;
        if (_secondsRemaining > 0) {
            _secondsRemaining--;
            updateCountdown();
        } else {
            Serial.println(F("[PAYMENT] Đã hết 15 phút chờ thanh toán -> Báo Server & Quay về Menu!"));
            if (_sceneManager && _sceneManager->getMqttService()) {
                const char* oCode = _sceneManager->getRentOrder().orderCode;
                _sceneManager->getMqttService()->publishKeypadAction("cancel_payment", oCode, "timeout");
            }
            if (_sceneManager) {
                _sceneManager->switchTo(SceneId::MAIN_MENU);
            }
            return;
        }
    }

    // 2. Chỉ Server/Webhook được xác nhận thanh toán. Không có phím
    // tắt cục bộ nào được phép bỏ qua cổng thanh toán.
    if (_deviceManager) {
        KeypadDriver& keypad = _deviceManager->getKeypadDriver();
        if (keypad.hasKey()) {
            char key = keypad.getKey();
            Serial.printf("[PAYMENT] Phím bấm: '%c'\n", key);

            if (key == 'C' || key == 'B' || key == '*') {
                Serial.println(F("[PAYMENT] Hủy giao dịch thanh toán (phím C/B) -> Gửi lệnh hủy tới Server & Quay về Menu"));
                if (_sceneManager && _sceneManager->getMqttService()) {
                    const char* oCode = _sceneManager->getRentOrder().orderCode;
                    _sceneManager->getMqttService()->publishKeypadAction("cancel_payment", oCode, "user_cancelled");
                }
                if (_sceneManager) {
                    _sceneManager->switchTo(SceneId::MAIN_MENU);
                }
            }
        }
    }
}

void ScenePayment::exit() {}
