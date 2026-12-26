#include "SceneDoorGuide.h"
#include "../../SceneManager.h"
#include "../../../devices/DeviceManager.h"
#include "../../../storage/StorageManager.h"
#include "../../../network/MqttService.h"
#include "SystemConfig.h"

static const uint16_t COLOR_BG  = TFT_BLACK; // 0x0000
static const uint16_t COLOR_09F = 0x04DF;    // #0099ff
static const uint16_t COLOR_TXT = TFT_WHITE; // 0xFFFF
static const uint16_t COLOR_ERR = 0xF800;    // Red

SceneDoorGuide::SceneDoorGuide()
    : _sceneManager(nullptr),
      _deviceManager(nullptr),
      _mode(Mode::SENDING),
      _step(Step::GUIDE),
      _boxIndex(0),
      _secondsRemaining(DOOR_SENDING_TIMEOUT_SEC),
      _lastTickTime(0),
      _lastDoorClosed(false),
      _lastAlarmTime(0),
      _alarmSounding(false),
      _isAlarmMuted(false),
      _blinkTime(0),
      _blinkState(false),
      _doorWarningUntil(0),
      _autoOpen(false) {}

void SceneDoorGuide::init(SceneManager* sceneManager, DeviceManager* deviceManager) {
    _sceneManager = sceneManager;
    _deviceManager = deviceManager;
}

void SceneDoorGuide::enter() {
    if (_mode == Mode::SENDING) {
        _boxIndex = (_sceneManager) ? _sceneManager->getRentOrder().assignedBox : 0;
    }
    if (_boxIndex < 0 || _boxIndex >= 5) _boxIndex = 0;

    const bool startWithOpenedDoor = _autoOpen;
    _autoOpen = false;
    _step = startWithOpenedDoor ? Step::SENDING : Step::GUIDE;
    _secondsRemaining = DOOR_SENDING_TIMEOUT_SEC; // 3 phút đếm ngược (180s)
    _lastTickTime = millis();
    _lastDoorClosed = false;
    _lastAlarmTime = 0;
    _alarmSounding = false;
    _isAlarmMuted = false;
    _blinkTime = millis();
    _blinkState = false;
    _doorWarningUntil = 0;
    _confirmAt = 0;

    // Đang trong quy trình mở tủ -> Không cho phép chuyển sang màn hình Chờ (Idle)
    if (_sceneManager) _sceneManager->setAllowIdleTransition(false);

    Serial.println(F("\n=============================================="));
    Serial.printf("[UI] Hiện Màn hình Hướng dẫn %s (Ngăn #%d)\n",
                  (_mode == Mode::PICKUP) ? "NHẬN ĐỒ" : "GỬI ĐỒ", _boxIndex + 1);
    Serial.println(F("==============================================\n"));

    if (startWithOpenedDoor) {
        Serial.println(F("[DOOR_GUIDE] Thanh toan da xac nhan, cho lenh mo tu tu Server."));
        renderSendingBase();
    } else {
        renderGuide();
    }
}

void SceneDoorGuide::renderGuide() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // 1. Header Bar 09F (giảm 3/4 còn 21px): Label "HƯỚNG DẪN"
    tft.fillRect(0, 0, 240, 21, COLOR_09F);
    if (_mode == Mode::PICKUP) {
        tftDriver.drawStringVN("HƯỚNG DẪN NHẬN ĐỒ", 120, 10, COLOR_BG, COLOR_09F, MC_DATUM);
    } else {
        tftDriver.drawStringVN("HƯỚNG DẪN", 120, 10, COLOR_BG, COLOR_09F, MC_DATUM);
    }

    // 2. Khung nội dung hướng dẫn (Y = 34..194)
    tft.fillRoundRect(10, 34, 220, 160, 6, COLOR_BG);
    tft.drawRoundRect(10, 34, 220, 160, 6, COLOR_09F);

    char openBuf[48];
    snprintf(openBuf, sizeof(openBuf), "Nhấn A để mở tủ số %d", _boxIndex + 1);
    tftDriver.drawStringVN(openBuf, 120, 50, COLOR_09F, COLOR_BG, MC_DATUM);

    if (_mode == Mode::PICKUP) {
        tftDriver.drawStringVN("Vui lòng lấy hết đồ,", 120, 72, COLOR_TXT, COLOR_BG, MC_DATUM);
        tftDriver.drawStringVN("sau đó đóng chặt cửa tủ", 120, 94, COLOR_TXT, COLOR_BG, MC_DATUM);
        tftDriver.drawStringVN("và nhấn phím [A]", 120, 116, COLOR_TXT, COLOR_BG, MC_DATUM);
        tftDriver.drawStringVN("để hoàn tất nhận hàng.", 120, 138, COLOR_09F, COLOR_BG, MC_DATUM);
    } else {
        tftDriver.drawStringVN("Bạn có 3p để gửi hàng", 120, 72, COLOR_TXT, COLOR_BG, MC_DATUM);
        tftDriver.drawStringVN("Sau khi gửi hàng,", 120, 94, COLOR_TXT, COLOR_BG, MC_DATUM);
        tftDriver.drawStringVN("vui lòng quay lại đây để", 120, 116, COLOR_TXT, COLOR_BG, MC_DATUM);
        tftDriver.drawStringVN("bấm xác nhận đã gửi.", 120, 138, COLOR_09F, COLOR_BG, MC_DATUM);
    }

    tftDriver.drawStringVN("Hotline hỗ trợ: 1234 5678", 120, 168, COLOR_09F, COLOR_BG, MC_DATUM);

    // 3. Nút bấm dưới cùng
    char btnBuf[32];
    snprintf(btnBuf, sizeof(btnBuf), "[A] MỞ TỦ SỐ %d    [C] Quay lại", _boxIndex + 1);
    tftDriver.drawStringVN(btnBuf, 120, 216, COLOR_TXT, COLOR_BG, MC_DATUM);
}

void SceneDoorGuide::renderSendingBase() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // 1. Header Bar 09F (giảm 3/4 còn 21px)
    tft.fillRect(0, 0, 240, 21, COLOR_09F);
    char headBuf[32];
    snprintf(headBuf, sizeof(headBuf), "%s - NGĂN #%d", 
             (_mode == Mode::PICKUP) ? "NHẬN ĐỒ" : "GỬI HÀNG", _boxIndex + 1);
    tftDriver.drawStringVN(headBuf, 120, 10, COLOR_BG, COLOR_09F, MC_DATUM);

    // 2. Khung đếm ngược thời gian
    tft.fillRoundRect(10, 34, 220, 50, 6, COLOR_BG);
    tft.drawRoundRect(10, 34, 220, 50, 6, COLOR_09F);
    tftDriver.drawStringVN("THỜI GIAN CÒN LẠI", 120, 44, COLOR_TXT, COLOR_BG, MC_DATUM);
    updateSendingClock();

    // 3. Khung trạng thái cảm biến cửa tủ
    tft.fillRoundRect(10, 88, 220, 66, 6, COLOR_BG);
    tft.drawRoundRect(10, 88, 220, 66, 6, COLOR_09F);
    updateDoorStatus(true);

    // 4. Nút bấm xác nhận hoàn thành
    tft.fillRoundRect(10, 160, 220, 38, 4, COLOR_BG);
    tft.drawRoundRect(10, 160, 220, 38, 4, COLOR_09F);
    if (_mode == Mode::PICKUP) {
        tftDriver.drawStringVN("[A] HOÀN TẤT NHẬN ĐỒ", 120, 179, COLOR_09F, COLOR_BG, MC_DATUM);
    } else {
        tftDriver.drawStringVN("[A] XÁC NHẬN ĐÃ GỬI", 120, 179, COLOR_09F, COLOR_BG, MC_DATUM);
    }

    // 5. Hotline hỗ trợ
    tftDriver.drawStringVN("Hotline hỗ trợ: 1234 5678", 120, 218, COLOR_TXT, COLOR_BG, MC_DATUM);
}

void SceneDoorGuide::updateSendingClock() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillRect(40, 56, 160, 24, COLOR_BG);

    int min = _secondsRemaining / 60;
    int sec = _secondsRemaining % 60;
    char timeBuf[16];
    snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", min, sec);

    tft.setTextSize(2);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(COLOR_09F, COLOR_BG);
    tft.drawString(timeBuf, 120, 66);
}

void SceneDoorGuide::updateDoorStatus(bool forceRedraw) {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    bool closed = _deviceManager->getLimitSwitchDriver().isClosed(_boxIndex);
    bool isWarning = (!closed && millis() < _doorWarningUntil);

    if (!forceRedraw && (closed == _lastDoorClosed) && !isWarning) return;
    _lastDoorClosed = closed;

    tft.fillRect(16, 92, 208, 58, COLOR_BG);

    if (closed) {
        _doorWarningUntil = 0; // Đã đóng cửa -> xóa cờ cảnh báo
        if (_mode == Mode::PICKUP) {
            tftDriver.drawStringVN("CỬA ĐÃ ĐÓNG (Đã lấy đồ)", 120, 108, COLOR_TXT, COLOR_BG, MC_DATUM);
            tftDriver.drawStringVN(">> Nhấn [A] để hoàn tất <<", 120, 130, COLOR_09F, COLOR_BG, MC_DATUM);
        } else {
            tftDriver.drawStringVN("CỬA ĐÃ ĐÓNG (Khóa chốt)", 120, 108, COLOR_TXT, COLOR_BG, MC_DATUM);
            tftDriver.drawStringVN(">> Nhấn [A] để hoàn tất <<", 120, 130, COLOR_09F, COLOR_BG, MC_DATUM);
        }
    } else {
        if (isWarning) {
            // Thay thế vào ô cửa đang mở trong 5s cảnh báo
            tftDriver.drawStringVN("HÃY ĐÓNG TỦ TRƯỚC", 120, 108, COLOR_ERR, COLOR_BG, MC_DATUM);
            tftDriver.drawStringVN("KHI BẤM PHÍM [A]!", 120, 130, COLOR_09F, COLOR_BG, MC_DATUM);
        } else {
            if (_mode == Mode::PICKUP) {
                tftDriver.drawStringVN("CỬA ĐANG MỞ (Hãy lấy đồ)", 120, 104, COLOR_09F, COLOR_BG, MC_DATUM);
                tftDriver.drawStringVN("Vui lòng lấy hết đồ", 120, 122, COLOR_TXT, COLOR_BG, MC_DATUM);
                tftDriver.drawStringVN(DOOR_SENSORS_ENABLED ? "và đóng chặt cửa tủ" : "Đóng cửa rồi nhấn [A]", 120, 140, COLOR_TXT, COLOR_BG, MC_DATUM);
            } else {
                tftDriver.drawStringVN("CỬA ĐANG MỞ (Hãy bỏ đồ)", 120, 108, COLOR_09F, COLOR_BG, MC_DATUM);
                tftDriver.drawStringVN(DOOR_SENSORS_ENABLED ? "Đang chờ đóng cửa tủ..." : "Đóng cửa rồi nhấn [A]", 120, 130, COLOR_TXT, COLOR_BG, MC_DATUM);
            }
        }
    }
}

void SceneDoorGuide::renderTimeoutOpen() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // Header cảnh báo (giảm 3/4 còn 21px)
    tft.fillRect(0, 0, 240, 21, COLOR_ERR);
    tftDriver.drawStringVN("CẢNH BÁO SỰ CỐ", 120, 10, COLOR_TXT, COLOR_ERR, MC_DATUM);

    // Khung cảnh báo nhấp nháy
    tft.fillRoundRect(10, 36, 220, 160, 6, COLOR_BG);
    tft.drawRoundRect(10, 36, 220, 160, 6, COLOR_ERR);

    tftDriver.drawStringVN("CỬA TỦ CHƯA ĐÓNG!", 120, 60, COLOR_ERR, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN("VUI LÒNG ĐÓNG CỬA", 120, 92, COLOR_TXT, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN("NGAY LẬP TỨC!", 120, 118, COLOR_09F, COLOR_BG, MC_DATUM);

    tftDriver.drawStringVN("Đã quá thời gian quy định", 120, 150, COLOR_TXT, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN("Hotline hỗ trợ: 1234 5678", 120, 172, COLOR_09F, COLOR_BG, MC_DATUM);

    // Footer
    tftDriver.drawStringVN(DOOR_SENSORS_ENABLED ? "Đang phát còi báo động..." : "Đóng cửa rồi nhấn [A]", 120, 218, COLOR_ERR, COLOR_BG, MC_DATUM);
}

void SceneDoorGuide::updateBlinkTimeoutOpen() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    _blinkState = !_blinkState;
    uint16_t boxColor = _blinkState ? COLOR_ERR : COLOR_TXT;
    tft.drawRoundRect(10, 36, 220, 160, 6, boxColor);
}

void SceneDoorGuide::completeOrder(bool isAutoTimeout) {
    Serial.printf("[DOOR_GUIDE] Hoàn tất %s cho Ngăn #%d (AutoTimeout: %s)\n", 
                  (_mode == Mode::PICKUP) ? "nhận đồ" : "gửi đồ",
                  _boxIndex + 1, isAutoTimeout ? "YES" : "NO");

    if (_sceneManager && _sceneManager->getMqttService()) {
        _sceneManager->getMqttService()->publishConfirmFinish(
            (_mode == Mode::PICKUP) ? "pickup_confirmed" : "deposit_confirmed", 
            _boxIndex
        );
    }

    if (_deviceManager) {
        _deviceManager->getBuzzerDriver().playSuccessMelody(); // Phát giai điệu 4 nốt vui tươi thay vì âm đơn kéo dài
        TftDriver& tftDriver = _deviceManager->getTftDriver();
        TFT_eSPI& tft = tftDriver.getTft();

        tft.fillScreen(COLOR_BG);
        tft.fillRoundRect(10, 36, 220, 156, 6, COLOR_BG);
        tft.drawRoundRect(10, 36, 220, 156, 6, COLOR_09F);

        if (isAutoTimeout) {
            tftDriver.drawStringVN("TỰ ĐỘNG HOÀN THÀNH!", 120, 60, COLOR_09F, COLOR_BG, MC_DATUM);
            tftDriver.drawStringVN("Cửa đã đóng an toàn.", 120, 90, COLOR_TXT, COLOR_BG, MC_DATUM);
            tftDriver.drawStringVN("Đơn hàng đã tự hoàn tất", 120, 118, COLOR_TXT, COLOR_BG, MC_DATUM);
            tftDriver.drawStringVN("do quá thời gian xác nhận.", 120, 140, COLOR_09F, COLOR_BG, MC_DATUM);
        } else if (_mode == Mode::PICKUP) {
            tftDriver.drawStringVN("NHẬN ĐỒ THÀNH CÔNG!", 120, 68, COLOR_09F, COLOR_BG, MC_DATUM);
            tftDriver.drawStringVN("Cửa tủ đã được đóng chặt.", 120, 102, COLOR_TXT, COLOR_BG, MC_DATUM);
            tftDriver.drawStringVN("Cảm ơn quý khách!", 120, 138, COLOR_09F, COLOR_BG, MC_DATUM);
        } else {
            tftDriver.drawStringVN("GỬI HÀNG THÀNH CÔNG!", 120, 68, COLOR_09F, COLOR_BG, MC_DATUM);
            tftDriver.drawStringVN("Cửa tủ đã được khóa chặt.", 120, 102, COLOR_TXT, COLOR_BG, MC_DATUM);
            tftDriver.drawStringVN("Cảm ơn quý khách!", 120, 138, COLOR_09F, COLOR_BG, MC_DATUM);
        }

        tftDriver.drawStringVN("Hotline hỗ trợ: 1234 5678", 120, 218, COLOR_09F, COLOR_BG, MC_DATUM);
        delay(2200);
    }

    _mode = Mode::SENDING; // Reset về chế độ gửi hàng mặc định

    if (_sceneManager) {
        _sceneManager->setAllowIdleTransition(true);
        _sceneManager->switchTo(SceneId::MAIN_MENU);
    }
}

void SceneDoorGuide::update() {
    if (!_deviceManager || !_sceneManager) return;
    unsigned long now = millis();

    if (!DOOR_SENSORS_ENABLED) {
        if (_confirmAt != 0) {
            // Chờ MqttService gửi xong sự kiện "đã đóng" rồi mới xác nhận hoàn tất
            if ((long)(now - _confirmAt) >= 0) {
                _confirmAt = 0;
                completeOrder(false);
            }
            return;
        }
        if (_step == Step::SENDING || _step == Step::TIMEOUT_OPEN) {
            LimitSwitchDriver& doors = _deviceManager->getLimitSwitchDriver();
            doors.assumeOpened(_boxIndex); // Giữ trạng thái mở cho tới khi khách bấm [A]

            KeypadDriver& keypad = _deviceManager->getKeypadDriver();
            if (keypad.hasKey()) {
                char key = keypad.getKey();
                if (key == 'A' || key == '#') {
                    Serial.printf("[DOOR_GUIDE] Khách xác nhận đã đóng cửa Ngăn #%d (không có cảm biến)\n", _boxIndex + 1);
                    doors.assumeClosed(_boxIndex);
                    _deviceManager->getBuzzerDriver().beep(100);
                    _confirmAt = (now + DOOR_CONFIRM_DELAY_MS) | 1UL;
                    return;
                }
            }
        }
    }

    // 1. Trạng thái GUIDE (Màn hình hướng dẫn)
    if (_step == Step::GUIDE) {
        KeypadDriver& keypad = _deviceManager->getKeypadDriver();
        if (keypad.hasKey()) {
            char key = keypad.getKey();
            if (key == 'A' || key == '#') {
                Serial.printf("[DOOR_GUIDE] Bấm A: Mở chốt servo tủ số %d\n", _boxIndex + 1);
                // Gạt servo mở chốt vật lý
                _deviceManager->getServoDriver().unlock(_boxIndex);
                delay(400);
                // Trả servo về vị trí chờ để lẫy vật lý tự sập khi đóng
                _deviceManager->getServoDriver().lock(_boxIndex, false);
                _deviceManager->getLimitSwitchDriver().assumeOpened(_boxIndex);

                if (_sceneManager && _sceneManager->getMqttService()) {
                    char boxStr[8];
                    snprintf(boxStr, sizeof(boxStr), "%d", _boxIndex);
                    const char* modeStr = (_mode == Mode::PICKUP) ? "pickup" : "deposit";
                    _sceneManager->getMqttService()->publishKeypadAction("open_confirmed", boxStr, modeStr);
                }

                _deviceManager->getBuzzerDriver().beep(150);

                _step = Step::SENDING;
                _secondsRemaining = DOOR_SENDING_TIMEOUT_SEC;
                _lastTickTime = now;
                _isAlarmMuted = false;
                renderSendingBase();
            } else if (key == 'C' || key == 'B' || key == '*') {
                if (_mode == Mode::PICKUP) {
                    _sceneManager->switchTo(SceneId::MAIN_MENU);
                } else {
                    _sceneManager->switchTo(SceneId::RESULT);
                }
            }
        }
    }
    // 2. Trạng thái SENDING (Đếm ngược 3 phút & đọc cảm biến cửa)
    else if (_step == Step::SENDING) {
        // Kiểm tra hết thời gian 5s cảnh báo đóng cửa -> phục hồi giao diện bình thường
        if (_doorWarningUntil > 0 && now >= _doorWarningUntil) {
            _doorWarningUntil = 0;
            updateDoorStatus(true);
        }

        // Cập nhật trạng thái cửa
        updateDoorStatus(false);

        bool closed = _deviceManager->getLimitSwitchDriver().isClosed(_boxIndex);

        // Đếm ngược mỗi giây
        if (now - _lastTickTime >= 1000UL) {
            _lastTickTime = now;
            if (_secondsRemaining > 0) {
                _secondsRemaining--;
                updateSendingClock();
            } else {
                // HẾT 3 PHÚT TIMEOUT
                if (closed) {
                    Serial.println(F("[DOOR_GUIDE] Hết 3p, cửa đã đóng -> Tự động hoàn thành!"));
                    completeOrder(true);
                } else {
                    Serial.println(F("[DOOR_GUIDE] Hết 3p mà CỬA VẪN MỞ -> Kích hoạt còi báo động!"));
                    _step = Step::TIMEOUT_OPEN;
                    _lastAlarmTime = now;
                    _blinkTime = now;
                    _blinkState = false;
                    renderTimeoutOpen();
                }
                return;
            }
        }

        // Người dùng bấm phím A để xác nhận hoàn thành
        KeypadDriver& keypad = _deviceManager->getKeypadDriver();
        if (keypad.hasKey()) {
            char key = keypad.getKey();
            if (key == 'A' || key == '#') {
                if (closed) {
                    completeOrder(false);
                } else {
                    Serial.println(F("[DOOR_GUIDE] Bấm A nhưng cửa vẫn mở -> Hiện cảnh báo trong 5s thế vào ô cửa!"));
                    _deviceManager->getBuzzerDriver().beep(150);
                    _doorWarningUntil = now + 5000UL;
                    updateDoorStatus(true);
                }
            }
        }
    }
    // 3. Trạng thái TIMEOUT_OPEN (Hết 3p mà cửa chưa đóng)
    else if (_step == Step::TIMEOUT_OPEN) {
        // Còi báo động kêu nhịp mỗi 500ms
        if (!_isAlarmMuted && (now - _lastAlarmTime >= 500UL)) {
            _lastAlarmTime = now;
            _deviceManager->getBuzzerDriver().beep(120);
        }

        // Nhấp nháy viền mỗi 600ms
        if (now - _blinkTime >= 600UL) {
            _blinkTime = now;
            updateBlinkTimeoutOpen();
        }

        // Kiểm tra xem cửa đã được đóng chưa: Đóng cửa thành công -> Tắt còi & về Menu luôn
        bool closed = _deviceManager->getLimitSwitchDriver().isClosed(_boxIndex);
        if (closed) {
            Serial.println(F("[DOOR_GUIDE] Cửa đã đóng -> Tắt còi báo động và quay về Menu ngay!"));
            _isAlarmMuted = true;

            if (_sceneManager) {
                _sceneManager->setAllowIdleTransition(true);
                _sceneManager->switchTo(SceneId::MAIN_MENU);
            }
            return;
        }

        // Không cho phép bấm A hoàn thành đơn khi cửa chưa đóng
        KeypadDriver& keypad = _deviceManager->getKeypadDriver();
        if (keypad.hasKey()) {
            char key = keypad.getKey();
            if (key == 'A' || key == '#') {
                _deviceManager->getBuzzerDriver().beep(200);
                TftDriver& tftDriver = _deviceManager->getTftDriver();
                tftDriver.drawStringVN("HÃY ĐÓNG CỬA TỦ NGAY!", 120, 192, COLOR_ERR, COLOR_BG, MC_DATUM);
            }
        }
    }
}

void SceneDoorGuide::exit() {
    _isAlarmMuted = true;
    if (_sceneManager) _sceneManager->setAllowIdleTransition(true);
}
