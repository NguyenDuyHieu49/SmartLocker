#include "SceneHelp.h"
#include "../../SceneManager.h"
#include "../../../devices/DeviceManager.h"

static const uint16_t COLOR_BG  = TFT_BLACK; // 0x0000
static const uint16_t COLOR_09F = 0x04DF;    // #0099ff
static const uint16_t COLOR_TXT = TFT_WHITE; // 0xFFFF

SceneHelp::SceneHelp()
    : _sceneManager(nullptr),
      _deviceManager(nullptr),
      _state(State::MENU) {}

void SceneHelp::init(SceneManager* sceneManager, DeviceManager* deviceManager) {
    _sceneManager = sceneManager;
    _deviceManager = deviceManager;
}

void SceneHelp::enter() {
    _state = State::MENU;
    renderMenu();
}

void SceneHelp::renderMenu() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // 1. Header Bar 09F (giảm 3/4 còn 21px)
    tft.fillRect(0, 0, 240, 21, COLOR_09F);
    tftDriver.drawStringVN("HƯỚNG DẪN SỬ DỤNG", 120, 10, COLOR_BG, COLOR_09F, MC_DATUM);

    // 2. Danh sách 3 mục (chỉ hiện label chính, không text trắng)
    struct HelpItem {
        const char* key;
        const char* label;
    };
    static const HelpItem items[3] = {
        { "1", "HƯỚNG DẪN GỬI HÀNG" },
        { "2", "HƯỚNG DẪN NHẬN HÀNG" },
        { "3", "BẢNG GIÁ DỊCH VỤ" }
    };

    int startY = 32;
    int cardH = 48;
    int spacing = 6;

    for (int i = 0; i < 3; ++i) {
        int cardY = startY + i * (cardH + spacing);

        tft.fillRoundRect(10, cardY, 220, cardH, 5, COLOR_BG);
        tft.drawRoundRect(10, cardY, 220, cardH, 5, COLOR_09F);

        // Badge phím số
        tft.fillRoundRect(16, cardY + 7, 34, 34, 4, COLOR_09F);
        tft.setTextColor(COLOR_BG, COLOR_09F);
        tft.setTextDatum(MC_DATUM);
        tft.setTextSize(2);
        tft.drawString(items[i].key, 33, cardY + 24);

        // Label chức năng màu 09F căn giữa theo chiều dọc
        tftDriver.drawStringVN(items[i].label, 58, cardY + 24, COLOR_09F, COLOR_BG, ML_DATUM);
    }

    // 3. Số Hotline ở menu chính
    tftDriver.drawStringVN("Hotline hỗ trợ: 1234 5678", 120, 198, COLOR_09F, COLOR_BG, MC_DATUM);

    // 4. Footer
    tftDriver.drawStringVN("[1..3] Xem chi tiết    [C] Menu", 120, 222, COLOR_09F, COLOR_BG, MC_DATUM);
}

void SceneHelp::renderSendGuide() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // Header Bar 09F (giảm 3/4 còn 21px)
    tft.fillRect(0, 0, 240, 21, COLOR_09F);
    tftDriver.drawStringVN("HƯỚNG DẪN GỬI HÀNG", 120, 10, COLOR_BG, COLOR_09F, MC_DATUM);

    tft.fillRoundRect(10, 32, 220, 160, 6, COLOR_BG);
    tft.drawRoundRect(10, 32, 220, 160, 6, COLOR_09F);

    tftDriver.drawStringVN("B1: Bấm [1] Thuê tủ", 20, 54, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN("B2: Chọn cỡ tủ & gói ngày", 20, 82, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN("B3: Quét QR thanh toán", 20, 110, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN("B4: Chụp mã OTP & bỏ đồ", 20, 138, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN("B5: Đóng sập cửa để khóa", 20, 166, COLOR_09F, COLOR_BG, ML_DATUM);

    tftDriver.drawStringVN("[C] Quay lại", 120, 215, COLOR_09F, COLOR_BG, MC_DATUM);
}

void SceneHelp::renderPickupGuide() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // Header Bar 09F (giảm 3/4 còn 21px)
    tft.fillRect(0, 0, 240, 21, COLOR_09F);
    tftDriver.drawStringVN("HƯỚNG DẪN NHẬN HÀNG", 120, 10, COLOR_BG, COLOR_09F, MC_DATUM);

    tft.fillRoundRect(10, 32, 220, 160, 6, COLOR_BG);
    tft.drawRoundRect(10, 32, 220, 160, 6, COLOR_09F);

    tftDriver.drawStringVN("B1: Bấm [2] Nhận đồ", 20, 54, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN("B2: Nhập mã OTP 8 số", 20, 82, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN("B3: Nộp phí nếu quá hạn", 20, 110, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN("B4: Tủ tự động mở khóa", 20, 138, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN("B5: Lấy đồ & đóng cửa", 20, 166, COLOR_09F, COLOR_BG, ML_DATUM);

    tftDriver.drawStringVN("[C] Quay lại", 120, 215, COLOR_09F, COLOR_BG, MC_DATUM);
}

void SceneHelp::renderPriceList() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // Header Bar 09F (giảm 3/4 còn 21px)
    tft.fillRect(0, 0, 240, 21, COLOR_09F);
    tftDriver.drawStringVN("BẢNG GIÁ DỊCH VỤ", 120, 10, COLOR_BG, COLOR_09F, MC_DATUM);

    tft.fillRoundRect(10, 36, 220, 150, 6, COLOR_BG);
    tft.drawRoundRect(10, 36, 220, 150, 6, COLOR_09F);

    tftDriver.drawStringVN("Gói 1: Ngắn ngày (3 ngày)", 20, 58, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN("Gói 2: Dài ngày (7 ngày)", 20, 88, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN("Phí quá hạn: Theo ngày", 20, 118, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN("Thanh toán quét mã VietQR", 20, 148, COLOR_09F, COLOR_BG, ML_DATUM);

    tftDriver.drawStringVN("[C] Quay lại", 120, 215, COLOR_09F, COLOR_BG, MC_DATUM);
}

void SceneHelp::update() {
    if (!_deviceManager || !_sceneManager) return;

    KeypadDriver& keypad = _deviceManager->getKeypadDriver();
    if (keypad.hasKey()) {
        char key = keypad.getKey();
        Serial.printf("[HELP] Phím bấm: '%c'\n", key);

        if (_state == State::MENU) {
            if (key == '1') {
                _state = State::SEND_GUIDE;
                renderSendGuide();
            } else if (key == '2') {
                _state = State::PICKUP_GUIDE;
                renderPickupGuide();
            } else if (key == '3') {
                _state = State::PRICE_LIST;
                renderPriceList();
            } else if (key == 'C' || key == 'B' || key == '*') {
                _sceneManager->switchTo(SceneId::MAIN_MENU);
            }
        } else {
            // Khi đang ở trang con, nhấn phím bất kỳ hoặc C/B để quay lại Menu Hướng dẫn
            if (key == 'C' || key == 'B' || key == '*' || key == 'A') {
                _state = State::MENU;
                renderMenu();
            }
        }
    }
}

void SceneHelp::exit() {}
