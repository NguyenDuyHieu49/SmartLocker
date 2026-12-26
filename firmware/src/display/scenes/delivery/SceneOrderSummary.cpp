#include "SceneOrderSummary.h"
#include "../../SceneManager.h"
#include "../../../devices/DeviceManager.h"
#include "../../../network/MqttService.h"
#include "../../../storage/StorageManager.h"

static const uint16_t COLOR_BG  = TFT_BLACK; // 0x0000
static const uint16_t COLOR_09F = 0x04DF;    // #0099ff
static const uint16_t COLOR_TXT = TFT_WHITE; // 0xFFFF
static const uint16_t COLOR_LINE = 0x322A; // RGB565 Dark slate

static void formatVnMoney(uint32_t amount, char* out, size_t outSize) {
    if (amount >= 1000000) {
        snprintf(out, outSize, "%lu.%03lu.%03luđ", amount / 1000000, (amount % 1000000) / 1000, amount % 1000);
    } else if (amount >= 1000) {
        snprintf(out, outSize, "%lu.%03luđ", amount / 1000, amount % 1000);
    } else {
        snprintf(out, outSize, "%luđ", amount);
    }
}

SceneOrderSummary::SceneOrderSummary()
    : _sceneManager(nullptr),
      _deviceManager(nullptr) {}

void SceneOrderSummary::init(SceneManager* sceneManager, DeviceManager* deviceManager) {
    _sceneManager = sceneManager;
    _deviceManager = deviceManager;
}

void SceneOrderSummary::enter() {
    Serial.println(F("\n=============================================="));
    Serial.println(F("[UI] Đang hiện màn hình Xác nhận đơn gửi đồ"));
    Serial.println(F("==============================================\n"));

    renderScreen();
}

void SceneOrderSummary::renderScreen() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // 1. Header Bar 09F
    tft.fillRect(0, 0, 240, 24, COLOR_09F);
    tftDriver.drawStringVN("XÁC NHẬN ĐƠN GỬI", 120, 12, COLOR_BG, COLOR_09F, MC_DATUM);

    // Thông tin đơn hàng
    int boxNum = _sceneManager ? (_sceneManager->getRentOrder().assignedBox + 1) : 1;
    int boxIdx = _sceneManager ? _sceneManager->getRentOrder().assignedBox : 0;
    BoxSize sz = _sceneManager ? _sceneManager->getRentOrder().size : BoxSize::SMALL;
    const char* szName = (sz == BoxSize::MEDIUM) ? "Vừa" : ((sz == BoxSize::LARGE) ? "Lớn" : "Bé");
    const char* phone = (_sceneManager && strlen(_sceneManager->getRentOrder().senderPhone) > 0)
                        ? _sceneManager->getRentOrder().senderPhone : "---";
    uint32_t price = _sceneManager ? _sceneManager->getRentOrder().price : 3000;

    uint32_t overduePerDay = 2000;
    if (_sceneManager && _sceneManager->getStorageManager()) {
        BoxPricingConfig cfg;
        _sceneManager->getStorageManager()->loadBoxPricingConfig(boxIdx, cfg);
        overduePerDay = cfg.overduePricePerDay;
    }

    char priceBuf[32];
    formatVnMoney(price, priceBuf, sizeof(priceBuf));

    char overdueBuf[32];
    formatVnMoney(overduePerDay, overdueBuf, sizeof(overdueBuf));
    char day2Buf[40];
    snprintf(day2Buf, sizeof(day2Buf), "+%s/ngày", overdueBuf);

    // 2. Khung nội dung chính
    tft.fillRoundRect(8, 30, 224, 154, 6, COLOR_BG);
    tft.drawRoundRect(8, 30, 224, 154, 6, COLOR_09F);

    // Dòng 1: Ngăn tủ
    tftDriver.drawStringVN("Ngăn tủ:", 18, 48, COLOR_09F, COLOR_BG, ML_DATUM);
    char boxBuf[32];
    snprintf(boxBuf, sizeof(boxBuf), "Ngăn #%d (Cỡ %s)", boxNum, szName);
    tftDriver.drawStringVN(boxBuf, 222, 48, COLOR_TXT, COLOR_BG, MR_DATUM);

    tft.drawFastHLine(18, 66, 204, COLOR_LINE);

    // Dòng 2: Số điện thoại người nhận
    tftDriver.drawStringVN("SĐT nhận:", 18, 84, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN(phone, 222, 84, COLOR_TXT, COLOR_BG, MR_DATUM);

    tft.drawFastHLine(18, 102, 204, COLOR_LINE);

    // Dòng 3: Cước do người nhận thanh toán khi lấy hàng
    tftDriver.drawStringVN("Người nhận trả:", 18, 120, COLOR_09F, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN(priceBuf, 222, 120, COLOR_TXT, COLOR_BG, MR_DATUM);

    tft.drawFastHLine(18, 138, 204, COLOR_LINE);

    // Dòng 4: Phụ phí từ ngày thứ 2
    tftDriver.drawStringVN("Từ ngày 2:", 18, 160, COLOR_TXT, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN(day2Buf, 222, 160, COLOR_09F, COLOR_BG, MR_DATUM);

    // 3. Lời nhắc
    tftDriver.drawStringVN("Shipper không cần thanh toán", 120, 196, COLOR_TXT, COLOR_BG, MC_DATUM);

    // 4. Footer hướng dẫn
    tftDriver.drawStringVN("[A] Tạo đơn/OTP    [C] Sửa lại", 120, 222, COLOR_09F, COLOR_BG, MC_DATUM);
}

void SceneOrderSummary::update() {
    if (!_deviceManager || !_sceneManager) return;

    KeypadDriver& keypad = _deviceManager->getKeypadDriver();
    if (keypad.hasKey()) {
        char key = keypad.getKey();
        Serial.printf("[ORDER_SUMMARY] Phím bấm: '%c'\n", key);

        if (key == 'A' || key == '#') {
            Serial.println(F("[ORDER_SUMMARY] Phím A: Tạo đơn không thu phí shipper -> Hiện OTP"));
            _deviceManager->getBuzzerDriver().beep(150);

            if (_sceneManager->getMqttService()) {
                BoxSize szEnum = _sceneManager->getRentOrder().size;
                const char* sz = (szEnum == BoxSize::MEDIUM) ? "M" : 
                                 ((szEnum == BoxSize::LARGE) ? "L" : "S");
                int days = _sceneManager->getRentOrder().days;
                const char* phone = _sceneManager->getRentOrder().senderPhone;
                _sceneManager->getMqttService()->publishDepositPhone(phone, sz, days);
            }

            _sceneManager->getSceneLoading().setMode(LoadingMode::CREATE_ORDER);
            _sceneManager->switchTo(SceneId::LOADING);
        } else if (key == 'C' || key == 'B' || key == '*') {
            Serial.println(F("[ORDER_SUMMARY] Phím C: Quay lại sửa số điện thoại"));
            _sceneManager->getSceneKeypad().setMode(KeypadMode::ENTER_RECIPIENT_PHONE);
            _sceneManager->switchTo(SceneId::KEYPAD);
        }
    }
}

void SceneOrderSummary::exit() {}
