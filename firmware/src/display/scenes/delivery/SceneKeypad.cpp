#include "SceneKeypad.h"
#include "../../SceneManager.h"
#include "../../../devices/DeviceManager.h"
#include "../../../network/MqttService.h"

static const uint16_t COLOR_BG  = TFT_BLACK; // 0x0000
static const uint16_t COLOR_09F = 0x04DF;    // #0099ff
static const uint16_t COLOR_TXT = TFT_WHITE; // 0xFFFF
static const uint16_t COLOR_ERR = 0xF800;    // Red

SceneKeypad::SceneKeypad()
    : _sceneManager(nullptr),
      _deviceManager(nullptr),
      _mode(KeypadMode::ENTER_RECIPIENT_PHONE),
      _len(0),
      _hasError(false),
      _errorShowTime(0) {
    _buffer[0] = '\0';
}

void SceneKeypad::init(SceneManager* sceneManager, DeviceManager* deviceManager) {
    _sceneManager = sceneManager;
    _deviceManager = deviceManager;
}

void SceneKeypad::setMode(KeypadMode mode) {
    _mode = mode;
}

void SceneKeypad::enter() {
    if (_mode == KeypadMode::ENTER_RECIPIENT_PHONE && _sceneManager && strlen(_sceneManager->getRentOrder().senderPhone) > 0) {
        strncpy(_buffer, _sceneManager->getRentOrder().senderPhone, sizeof(_buffer) - 1);
        _buffer[sizeof(_buffer) - 1] = '\0';
        _len = strlen(_buffer);
    } else {
        _len = 0;
        _buffer[0] = '\0';
    }
    _hasError = false;
    _errorShowTime = 0;

    // Đang nhập liệu bàn phím -> Chặn chuyển sang SceneIdle
    if (_sceneManager) _sceneManager->setAllowIdleTransition(false);

    Serial.println(F("\n=============================================="));
    Serial.println(F("[UI] Đang hiện màn hình Bàn phím nhập SĐT"));
    Serial.println(F("==============================================\n"));

    renderScreen();
}

void SceneKeypad::renderScreen() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // 1. Header Bar 09F (giảm 3/4 còn 21px)
    tft.fillRect(0, 0, 240, 21, COLOR_09F);
    if (_mode == KeypadMode::ENTER_RECIPIENT_PHONE) {
        tftDriver.drawStringVN("NHẬP SỐ ĐIỆN THOẠI", 120, 10, COLOR_BG, COLOR_09F, MC_DATUM);
    } else if (_mode == KeypadMode::ENTER_PICKUP_OTP) {
        tftDriver.drawStringVN("NHẬP MÃ NHẬN ĐỒ", 120, 10, COLOR_BG, COLOR_09F, MC_DATUM);
    } else {
        tftDriver.drawStringVN("MÃ PIN KỸ THUẬT", 120, 10, COLOR_BG, COLOR_09F, MC_DATUM);
    }

    // 2. Khung nội dung chính
    tft.fillRoundRect(10, 28, 220, 176, 6, COLOR_BG);
    tft.drawRoundRect(10, 28, 220, 176, 6, COLOR_09F);

    if (_mode == KeypadMode::ENTER_PICKUP_OTP) {
        tftDriver.drawStringVN("Vui lòng nhập", 120, 48, COLOR_TXT, COLOR_BG, MC_DATUM);
        tftDriver.drawStringVN("mã lấy hàng gồm 8 số", 120, 68, COLOR_09F, COLOR_BG, MC_DATUM);
    } else {
        tftDriver.drawStringVN("Thông báo sẽ gửi về", 120, 48, COLOR_TXT, COLOR_BG, MC_DATUM);
        tftDriver.drawStringVN("số của bạn", 120, 68, COLOR_09F, COLOR_BG, MC_DATUM);
    }

    // Ô nhập số: Đẩy xuống Y = 88, H = 48
    tft.fillRoundRect(14, 88, 212, 48, 4, COLOR_BG);
    tft.drawRoundRect(14, 88, 212, 48, 4, COLOR_09F);

    // Nút Xóa: Đẩy xuống Y = 146, H = 34
    tft.fillRoundRect(60, 146, 120, 34, 4, COLOR_BG);
    tft.drawRoundRect(60, 146, 120, 34, 4, COLOR_09F);
    tftDriver.drawStringVN("[*] XÓA", 120, 163, COLOR_09F, COLOR_BG, MC_DATUM);

    updateInputDisplay();

    // 3. Footer
    tftDriver.drawStringVN("[A] Tiếp tục    [C] Quay lại", 120, 220, COLOR_09F, COLOR_BG, MC_DATUM);
}

void SceneKeypad::updateInputDisplay() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    // Xóa vùng hiển thị số bên trong ô nhập
    tft.fillRect(16, 90, 208, 44, COLOR_BG);

    // Hiển thị số đã gõ với cỡ chữ to hơn (size 3)
    if (_len > 0) {
        tft.setTextDatum(MC_DATUM);
        tft.setTextSize(3);
        tft.setTextColor(COLOR_TXT, COLOR_BG);
        tft.drawString(_buffer, 120, 112);
    }

    // Vùng thông báo lỗi bên dưới nút Xóa
    tft.fillRect(16, 184, 208, 18, COLOR_BG);
    if (_hasError) {
        if (_mode == KeypadMode::ENTER_PICKUP_OTP) {
            tftDriver.drawStringVN("Chưa nhập đủ 8 số!", 120, 192, COLOR_ERR, COLOR_BG, MC_DATUM);
        } else if (_len > 0 && _buffer[0] != '0') {
            tftDriver.drawStringVN("SĐT bắt đầu bằng 0!", 120, 192, COLOR_ERR, COLOR_BG, MC_DATUM);
        } else {
            tftDriver.drawStringVN("Chưa nhập đủ 10 số!", 120, 192, COLOR_ERR, COLOR_BG, MC_DATUM);
        }
    }
}

void SceneKeypad::update() {
    if (!_deviceManager || !_sceneManager) return;

    // Tự xóa thông báo lỗi sau 3 giây
    if (_hasError && millis() - _errorShowTime >= 3000UL) {
        _hasError = false;
        updateInputDisplay();
    }

    KeypadDriver& keypad = _deviceManager->getKeypadDriver();
    if (keypad.hasKey()) {
        char key = keypad.getKey();
        Serial.printf("[KEYPAD] Phím bấm: '%c'\n", key);

        uint8_t maxLen = (_mode == KeypadMode::ENTER_PICKUP_OTP) ? 8 : 10;
        if (key >= '0' && key <= '9') {
            if (_mode == KeypadMode::ENTER_RECIPIENT_PHONE && _len == 0 && key != '0') {
                Serial.println(F("[KEYPAD] SĐT phải bắt đầu bằng số 0!"));
                _hasError = true;
                _errorShowTime = millis();
                _deviceManager->getBuzzerDriver().beep(200);
                updateInputDisplay();
            } else if (_len < maxLen) {
                _buffer[_len++] = key;
                _buffer[_len] = '\0';
                _hasError = false;
                updateInputDisplay();
            }
        } else if (key == '*') {
            if (_len > 0) {
                _len--;
                _buffer[_len] = '\0';
                _hasError = false;
                updateInputDisplay();
            }
        } else if (key == 'A' || key == '#') {
            if (_mode == KeypadMode::ENTER_PICKUP_OTP) {
                // Nhập đủ 8 số OTP -> Chuyển sang màn hình Loading chờ server xác thực
                if (_len == 8) {
                    Serial.printf("[KEYPAD] Mã nhận đồ 8 số: %s -> Chờ server xác thực\n", _buffer);
                    if (_sceneManager && _sceneManager->getMqttService()) {
                        _sceneManager->getMqttService()->publishKeypadAction("pickup_otp", _buffer);
                    }
                    _sceneManager->getSceneLoading().setMode(LoadingMode::VERIFY_OTP);
                    _sceneManager->getSceneLoading().setVerifyOtp(_buffer);
                    _sceneManager->switchTo(SceneId::LOADING);
                } else {
                    Serial.println(F("[KEYPAD] Chưa nhập đủ 8 số OTP!"));
                    _hasError = true;
                    _errorShowTime = millis();
                    _deviceManager->getBuzzerDriver().beep(200);
                    updateInputDisplay();
                }
            } else {
                // Nhập số điện thoại 10 số bắt đầu bằng 0
                if (_len == 10 && _buffer[0] == '0') {
                    Serial.printf("[KEYPAD] SĐT 10 số: %s -> Chuyển sang màn hình Xác nhận đơn gửi\n", _buffer);
                    snprintf(_sceneManager->getRentOrder().senderPhone, 
                             sizeof(_sceneManager->getRentOrder().senderPhone), 
                             "%s", _buffer);
                    _sceneManager->switchTo(SceneId::ORDER_SUMMARY);
                } else if (_len > 0 && _buffer[0] != '0') {
                    Serial.println(F("[KEYPAD] SĐT phải bắt đầu bằng số 0!"));
                    _hasError = true;
                    _errorShowTime = millis();
                    _deviceManager->getBuzzerDriver().beep(200);
                    updateInputDisplay();
                } else {
                    Serial.println(F("[KEYPAD] Chưa nhập đủ 10 số!"));
                    _hasError = true;
                    _errorShowTime = millis();
                    _deviceManager->getBuzzerDriver().beep(200);
                    updateInputDisplay();
                }
            }
        } else if (key == 'C' || key == 'B') {
            if (_mode == KeypadMode::ENTER_PICKUP_OTP) {
                Serial.println(F("[KEYPAD] Phím C: Thoát về Menu chính."));
                _sceneManager->switchTo(SceneId::MAIN_MENU);
            } else {
                Serial.println(F("[KEYPAD] Phím C: Hủy quay lại màn hình Chọn kích cỡ."));
                _sceneManager->switchTo(SceneId::BOX_SELECT);
            }
        }
    }
}

void SceneKeypad::exit() {
    _len = 0;
    _buffer[0] = '\0';
    if (_sceneManager) _sceneManager->setAllowIdleTransition(true);
}
