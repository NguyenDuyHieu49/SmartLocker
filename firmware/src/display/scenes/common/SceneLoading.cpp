#include "SceneLoading.h"
#include "../../SceneManager.h"
#include "../../../devices/DeviceManager.h"
#include "../../../storage/StorageManager.h"
#include "../../../network/MqttService.h"

SceneLoading::SceneLoading() 
    : _sceneManager(nullptr), 
      _deviceManager(nullptr), 
      _mode(LoadingMode::CHECK_BOX), 
      _state(State::SPINNING), 
      _enterTime(0), 
      _lastAnimTime(0), 
      _errorEnterTime(0), 
      _animStep(0) {
    _verifyOtp[0] = '\0';
    _errorTitle[0] = '\0';
    _errorMsg[0] = '\0';
}

void SceneLoading::init(SceneManager* sceneManager, DeviceManager* deviceManager) {
    _sceneManager = sceneManager;
    _deviceManager = deviceManager;
}

void SceneLoading::setMode(LoadingMode mode) {
    _mode = mode;
}

void SceneLoading::setVerifyOtp(const char* otp) {
    _mode = LoadingMode::VERIFY_OTP;
    if (otp) {
        strncpy(_verifyOtp, otp, sizeof(_verifyOtp) - 1);
        _verifyOtp[sizeof(_verifyOtp) - 1] = '\0';
    } else {
        _verifyOtp[0] = '\0';
    }
}

void SceneLoading::enter() {
    Serial.println(F("\n=============================================="));
    Serial.println(F("[UI] Đang hiện màn hình Loading (Chờ xử lý)"));
    Serial.printf("[LOADING] Chế độ: %s\n", 
                  (_mode == LoadingMode::CHECK_BOX) ? "CHECK_BOX" : 
                  (_mode == LoadingMode::CREATE_ORDER) ? "CREATE_ORDER" : "VERIFY_OTP");
    Serial.println(F("==============================================\n"));

    _enterTime = millis();
    _lastAnimTime = 0;
    _animStep = 0;
    _state = State::SPINNING;

    renderBase();

    if (_mode == LoadingMode::CHECK_BOX && _sceneManager) {
        BoxSize szEnum = _sceneManager->getRentOrder().size;
        const char* sz = (szEnum == BoxSize::MEDIUM) ? "M" : 
                         ((szEnum == BoxSize::LARGE) ? "L" : "S");
        Serial.printf("[LOADING] Gửi yêu cầu kiểm tra ngăn trống cỡ '%s' lên Server qua MQTT...\n", sz);
        if (_sceneManager->getMqttService()) {
            _sceneManager->getMqttService()->publishKeypadAction("check_box", sz);
        }
    }
}

static const uint16_t COLOR_BG  = TFT_BLACK; // 0x0000
static const uint16_t COLOR_09F = 0x04DF;    // #0099ff
static const uint16_t COLOR_TXT = TFT_WHITE; // 0xFFFF

void SceneLoading::renderBase() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // Header Bar 09F (giảm 3/4 còn 24px)
    tft.fillRect(0, 0, 240, 24, COLOR_09F);
    tftDriver.drawStringVN("ĐANG XỬ LÝ...", 120, 12, COLOR_BG, COLOR_09F, MC_DATUM);

    // Thông điệp trạng thái bên dưới spinner
    if (_mode == LoadingMode::CHECK_BOX) {
        tftDriver.drawStringVN("Kiểm tra ngăn tủ trống...", 120, 145, COLOR_TXT, COLOR_BG, MC_DATUM);
    } else if (_mode == LoadingMode::CREATE_ORDER) {
        tftDriver.drawStringVN("Khởi tạo mã thanh toán...", 120, 145, COLOR_TXT, COLOR_BG, MC_DATUM);
        tftDriver.drawStringVN("Cổng thanh toán VietQR", 120, 165, COLOR_09F, COLOR_BG, MC_DATUM);
    } else {
        tftDriver.drawStringVN("Xác thực mã nhận đồ...", 120, 145, COLOR_TXT, COLOR_BG, MC_DATUM);
        tftDriver.drawStringVN("Kết nối máy chủ SmartBox", 120, 165, COLOR_09F, COLOR_BG, MC_DATUM);
    }

    tftDriver.drawStringVN("Vui lòng đợi giây lát", 120, 195, COLOR_TXT, COLOR_BG, MC_DATUM);

    updateSpinner();
}

void SceneLoading::updateSpinner() {
    if (!_deviceManager) return;
    TFT_eSPI& tft = _deviceManager->getTftDriver().getTft();

    // Tọa độ 8 chấm tròn xoay quanh tâm (120, 95) bán kính 26
    static const int dotX[8] = { 146, 138, 120, 102,  94, 102, 120, 138 };
    static const int dotY[8] = {  95, 113, 121, 113,  95,  77,  69,  77 };

    for (int i = 0; i < 8; ++i) {
        // Xóa chấm cũ bằng nền đen
        tft.fillCircle(dotX[i], dotY[i], 6, COLOR_BG);

        if (i == _animStep) {
            tft.fillCircle(dotX[i], dotY[i], 5, COLOR_09F);
        } else if (i == (_animStep + 7) % 8) {
            tft.fillCircle(dotX[i], dotY[i], 4, COLOR_TXT);
        } else {
            tft.drawCircle(dotX[i], dotY[i], 2, COLOR_TXT);
        }
    }
}

void SceneLoading::renderErrorNoBox() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // Header 09F (giảm 3/4 còn 24px)
    tft.fillRect(0, 0, 240, 24, COLOR_09F);
    tftDriver.drawStringVN("THÔNG BÁO", 120, 12, COLOR_BG, COLOR_09F, MC_DATUM);

    // Khung thông báo giữa
    tft.fillRoundRect(12, 50, 216, 120, 6, COLOR_BG);
    tft.drawRoundRect(12, 50, 216, 120, 6, COLOR_09F);

    tftDriver.drawStringVN("HẾT NGĂN TỦ!", 120, 75, COLOR_09F, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN("Kích cỡ bạn chọn hiện", 120, 103, COLOR_TXT, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN("không còn ngăn trống.", 120, 121, COLOR_TXT, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN("Vui lòng chọn cỡ khác!", 120, 145, COLOR_09F, COLOR_BG, MC_DATUM);

    // Footer Tiếng Việt
    tftDriver.drawStringVN("Tự quay lại sau 2 giây...", 120, 195, COLOR_TXT, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN("Nhấn [C] để chọn lại", 120, 215, COLOR_09F, COLOR_BG, MC_DATUM);
}

void SceneLoading::renderTimeout() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // Header 09F (giảm 3/4 còn 24px)
    tft.fillRect(0, 0, 240, 24, COLOR_09F);
    tftDriver.drawStringVN("LỖI TIMEOUT", 120, 12, COLOR_BG, COLOR_09F, MC_DATUM);

    tft.fillRoundRect(12, 55, 216, 110, 6, COLOR_BG);
    tft.drawRoundRect(12, 55, 216, 110, 6, COLOR_09F);

    tftDriver.drawStringVN("HẾT GIỜ CHỜ!", 120, 80, COLOR_09F, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN("Máy chủ không phản hồi", 120, 110, COLOR_TXT, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN("Vui lòng thử lại sau.", 120, 132, COLOR_TXT, COLOR_BG, MC_DATUM);

    tftDriver.drawStringVN("Tự về Menu sau 2 giây...", 120, 195, COLOR_09F, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN("Bấm phím bất kỳ để về", 120, 215, COLOR_TXT, COLOR_BG, MC_DATUM);
}

void SceneLoading::update() {
    unsigned long now = millis();

    // 1. Nếu đang xoay loading (SPINNING)
    if (_state == State::SPINNING) {
        // Cập nhật hoạt ảnh spinner mỗi 100ms
        if (now - _lastAnimTime >= 100) {
            _lastAnimTime = now;
            _animStep = (_animStep + 1) % 8;
            updateSpinner();
        }

        // Tồn tại ít nhất 1000ms (1s) trước khi xử lý kết quả
        if (now - _enterTime >= 1000) {
            if (_mode == LoadingMode::CHECK_BOX || _mode == LoadingMode::VERIFY_OTP) {
                // Đang chờ Server phản hồi qua MQTT (cmd/ui: door_guide, overdue, alert)
                // Nếu quá 10s sẽ tự kích hoạt renderTimeout() bên dưới
            } else if (_mode == LoadingMode::CREATE_ORDER) {
                Serial.println(F("[LOADING] Tạo đơn hàng & mã QR thanh toán thành công!"));
                _sceneManager->switchTo(SceneId::PAYMENT);
                return;
            }
        }

        // Kiểm tra timeout 10s (10000ms)
        if (now - _enterTime >= 10000) {
            Serial.println(F("[LOADING] Lỗi timeout: Server không trả lời sau 10s!"));
            _state = State::TIMEOUT;
            _errorEnterTime = now;
            renderTimeout();
            if (_deviceManager) {
                _deviceManager->getBuzzerDriver().beep(250);
            }
            return;
        }
    } 
    // 2. Nếu đang ở màn hình báo Hết tủ
    else if (_state == State::ERROR_NO_BOX) {
        bool userTrigger = false;
        if (_deviceManager && _deviceManager->getKeypadDriver().hasKey()) {
            _deviceManager->getKeypadDriver().getKey();
            userTrigger = true;
        }
        if (userTrigger || (now - _errorEnterTime >= 2500)) {
            Serial.println(F("[LOADING] Quay lại màn hình chọn kích cỡ tủ."));
            _sceneManager->switchTo(SceneId::BOX_SELECT);
            return;
        }
    }
    // 3. Nếu đang ở màn hình báo Lỗi từ Server (Alert)
    else if (_state == State::ERROR_ALERT) {
        bool userTrigger = false;
        if (_deviceManager && _deviceManager->getKeypadDriver().hasKey()) {
            _deviceManager->getKeypadDriver().getKey();
            userTrigger = true;
        }
        if (userTrigger || (now - _errorEnterTime >= 2500)) {
            if (_mode == LoadingMode::VERIFY_OTP) {
                Serial.println(F("[LOADING] Lỗi xác thực OTP -> Quay lại màn hình nhập OTP."));
                _sceneManager->getSceneKeypad().setMode(KeypadMode::ENTER_PICKUP_OTP);
                _sceneManager->switchTo(SceneId::KEYPAD);
            } else if (_mode == LoadingMode::CHECK_BOX) {
                Serial.println(F("[LOADING] Lỗi kiểm tra tủ -> Quay lại chọn kích cỡ."));
                _sceneManager->switchTo(SceneId::BOX_SELECT);
            } else {
                _sceneManager->switchTo(SceneId::MAIN_MENU);
            }
            return;
        }
    }
    // 4. Nếu đang ở màn hình báo Timeout
    else if (_state == State::TIMEOUT) {
        bool userTrigger = false;
        if (_deviceManager && _deviceManager->getKeypadDriver().hasKey()) {
            _deviceManager->getKeypadDriver().getKey();
            userTrigger = true;
        }
        if (userTrigger || (now - _errorEnterTime >= 2500)) {
            Serial.println(F("[LOADING] Quay lại màn hình Menu."));
            _sceneManager->switchTo(SceneId::MAIN_MENU);
            return;
        }
    }
}

void SceneLoading::exit() {}

void SceneLoading::showError(const char* title, const char* msg) {
    _state = State::ERROR_ALERT;
    _errorEnterTime = millis();
    strncpy(_errorTitle, (title && strlen(title) > 0) ? title : "THÔNG BÁO", sizeof(_errorTitle) - 1);
    _errorTitle[sizeof(_errorTitle) - 1] = '\0';
    strncpy(_errorMsg, (msg && strlen(msg) > 0) ? msg : "Mã OTP không hợp lệ!", sizeof(_errorMsg) - 1);
    _errorMsg[sizeof(_errorMsg) - 1] = '\0';
    renderErrorAlert();
    if (_deviceManager) {
        _deviceManager->getBuzzerDriver().beep(200);
    }
}

void SceneLoading::renderErrorAlert() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // Header Bar 09F
    tft.fillRect(0, 0, 240, 24, COLOR_09F);
    tftDriver.drawStringVN(_errorTitle, 120, 12, COLOR_BG, COLOR_09F, MC_DATUM);

    // Khung thông báo giữa
    tft.fillRoundRect(12, 50, 216, 120, 6, COLOR_BG);
    tft.drawRoundRect(12, 50, 216, 120, 6, COLOR_09F);

    tftDriver.drawStringVN("THÔNG BÁO", 120, 75, COLOR_09F, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN(_errorMsg, 120, 110, COLOR_TXT, COLOR_BG, MC_DATUM);

    // Footer Tiếng Việt
    tftDriver.drawStringVN("Tự quay lại sau 2 giây...", 120, 195, COLOR_TXT, COLOR_BG, MC_DATUM);
    tftDriver.drawStringVN("Nhấn phím bất kỳ để tiếp tục", 120, 215, COLOR_09F, COLOR_BG, MC_DATUM);
}
 
void SceneLoading::onBoxAvailableResult(bool available, int assignedBox) {
    if (_mode != LoadingMode::CHECK_BOX || _state != State::SPINNING) return;

    if (available && assignedBox >= 0) {
        Serial.printf("[LOADING] Server phản hồi: Có ngăn trống #%d (index %d)!\n", assignedBox + 1, assignedBox);
        if (_sceneManager) {
            RentOrder& order = _sceneManager->getRentOrder();
            order.assignedBox = assignedBox;
            order.days = 1;
            order.senderPhone[0] = '\0';
            StorageManager* sm = _sceneManager->getStorageManager();
            if (sm) {
                BoxPricingConfig cfg;
                sm->loadBoxPricingConfig(assignedBox, cfg);
                order.price = cfg.basePrice;
            } else {
                order.price = 5000;
            }
            _sceneManager->getSceneKeypad().setMode(KeypadMode::ENTER_RECIPIENT_PHONE);
            _sceneManager->switchTo(SceneId::KEYPAD);
        }
    } else {
        Serial.println(F("[LOADING] Server phản hồi: Hết ngăn tủ phù hợp!"));
        _state = State::ERROR_NO_BOX;
        _errorEnterTime = millis();
        renderErrorNoBox();
        if (_deviceManager) {
            _deviceManager->getBuzzerDriver().beep(200);
        }
    }
}
