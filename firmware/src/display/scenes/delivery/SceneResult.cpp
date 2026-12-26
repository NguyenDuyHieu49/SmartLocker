#include "SceneResult.h"
#include "../../SceneManager.h"
#include "../../../devices/DeviceManager.h"

SceneResult::SceneResult() 
    : _sceneManager(nullptr), 
      _deviceManager(nullptr), 
      _enterTime(0), 
      _lastTickTime(0), 
      _secondsRemaining(60) {}

void SceneResult::init(SceneManager* sceneManager, DeviceManager* deviceManager) {
    _sceneManager = sceneManager;
    _deviceManager = deviceManager;
}

void SceneResult::enter() {
    Serial.println(F("\n=============================================="));
    Serial.println(F("[UI] Đang hiện màn hình Kết quả Gửi đồ (OTP)"));
    Serial.println(F("==============================================\n"));

    _enterTime = millis();
    _lastTickTime = millis();
    _secondsRemaining = 60; // 60 giây đếm ngược tự đóng

    renderScreen();
}

static const uint16_t COLOR_BG  = TFT_BLACK; // 0x0000
static const uint16_t COLOR_09F = 0x04DF;    // #0099ff
static const uint16_t COLOR_TXT = TFT_WHITE; // 0xFFFF

void SceneResult::renderScreen() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // 1. Header Bar 09F (giảm 3/4 còn 20px): Label "CHỤP LẠI MÃ" kèm số ngăn
    int boxNum = (_sceneManager) ? (_sceneManager->getRentOrder().assignedBox + 1) : 1;
    tft.fillRect(0, 0, 240, 20, COLOR_09F);
    char headerBuf[32];
    snprintf(headerBuf, sizeof(headerBuf), "VUI LÒNG LƯU LẠI MÃ");
    tftDriver.drawStringVN(headerBuf, 120, 10, COLOR_BG, COLOR_09F, MC_DATUM);

    // 2. Chỉ hiển thị OTP dạng số. QR được dành riêng cho thanh toán nhận hàng.
    const char* otp = (_sceneManager) ? _sceneManager->getRentOrder().otp : "00000000";
    tftDriver.drawStringVN("MÃ OTP NHẬN HÀNG", 120, 58, COLOR_TXT, COLOR_BG, MC_DATUM);
    tft.setTextColor(COLOR_09F, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.setTextSize(3);
    tft.drawString(otp, 120, 104);

    // 3. Nhắc shipper lưu/chuyển OTP cho người nhận.
    tftDriver.drawStringVN("Lưu hoặc gửi mã cho người nhận", 120, 154, COLOR_TXT, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN("QR chỉ dùng khi thanh toán", 120, 180, COLOR_09F, COLOR_BG, MC_DATUM);

    // 4. Nút dưới cùng: lưu OTP xong thì A để mở ngăn gửi hàng.
    tft.fillRoundRect(10, 204, 220, 30, 4, COLOR_BG);
    tft.drawRoundRect(10, 204, 220, 30, 4, COLOR_09F);
    updateCountdown();
}

void SceneResult::updateCountdown() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    // Cập nhật nội dung bên trong nút [A] mà không chớp toàn màn hình
    tft.fillRect(12, 206, 216, 26, COLOR_BG);

    char btnBuf[32];
    snprintf(btnBuf, sizeof(btnBuf), "[A] MỞ TỦ GỬI (%ds)", _secondsRemaining);
    tftDriver.drawStringVN(btnBuf, 120, 219, COLOR_09F, COLOR_BG, MC_DATUM);
}

void SceneResult::update() {
    unsigned long now = millis();

    // 1. Cập nhật đếm ngược mỗi giây (1000ms)
    if (now - _lastTickTime >= 1000UL) {
        _lastTickTime = now;
        if (_secondsRemaining > 0) {
            _secondsRemaining--;
            updateCountdown();
        } else {
            Serial.println(F("[RESULT] Hết đếm ngược -> Chuyển sang màn hình Hướng dẫn mở tủ."));
            if (_sceneManager) {
                _sceneManager->getSceneDoorGuide().setMode(SceneDoorGuide::Mode::SENDING);
                _sceneManager->switchTo(SceneId::DOOR_GUIDE);
            }
            return;
        }
    }

    // 2. Lắng nghe phím bấm: A để tiếp tục sang Hướng dẫn mở tủ, B để về Menu
    if (_deviceManager) {
        KeypadDriver& keypad = _deviceManager->getKeypadDriver();
        if (keypad.hasKey()) {
            char key = keypad.getKey();
            Serial.printf("[RESULT] Phím bấm: '%c'\n", key);

            if (key == 'A' || key == '#') {
                Serial.println(F("[RESULT] Nhấn A -> Chuyển sang màn hình Hướng dẫn mở tủ."));
                if (_sceneManager) {
                    _sceneManager->getSceneDoorGuide().setMode(SceneDoorGuide::Mode::SENDING);
                    _sceneManager->switchTo(SceneId::DOOR_GUIDE);
                }
            } else if (key == 'C' || key == 'B' || key == '*') {
                Serial.println(F("[RESULT] Nhấn C/B -> Thoát về Menu chính."));
                if (_sceneManager) {
                    _sceneManager->switchTo(SceneId::MAIN_MENU);
                }
            }
        }
    }
}

void SceneResult::exit() {}
