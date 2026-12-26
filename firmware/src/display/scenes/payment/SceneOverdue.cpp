#include "SceneOverdue.h"
#include "../../SceneManager.h"
#include "../../../devices/DeviceManager.h"

static const uint16_t COLOR_BG  = TFT_BLACK; // 0x0000
static const uint16_t COLOR_09F = 0x04DF;    // #0099ff
static const uint16_t COLOR_TXT = TFT_WHITE; // 0xFFFF

SceneOverdue::SceneOverdue()
    : _sceneManager(nullptr),
      _deviceManager(nullptr),
      _overdueDays(2),
      _pricePerDay(3000),
      _boxNumber(1) {}

void SceneOverdue::init(SceneManager* sceneManager, DeviceManager* deviceManager) {
    _sceneManager = sceneManager;
    _deviceManager = deviceManager;
}

void SceneOverdue::setOverdue(int days, uint32_t pricePerDay, int boxNumber) {
    _overdueDays = (days > 0) ? days : 1;
    _pricePerDay = (pricePerDay > 0) ? pricePerDay : 3000;
    _boxNumber = (boxNumber > 0) ? boxNumber : 1;
}

void SceneOverdue::enter() {
    Serial.println(F("\n=============================================="));
    Serial.println(F("[UI] Đang hiện màn hình Thông báo Quá hạn (SceneOverdue)"));
    Serial.printf("[OVERDUE] Ngăn #%d | Quá hạn %d ngày | Đơn giá %lu đ/ngày | Tổng phí: %lu đ\n",
                  _boxNumber, _overdueDays, (unsigned long)_pricePerDay,
                  (unsigned long)(_overdueDays * _pricePerDay));
    Serial.println(F("==============================================\n"));

    renderScreen();
}

void SceneOverdue::renderScreen() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    tft.fillScreen(COLOR_BG);

    // 1. Header Bar 09F (giảm 3/4 còn 22px)
    tft.fillRect(0, 0, 240, 22, COLOR_09F);
    tftDriver.drawStringVN("QUÁ HẠN GỬI HÀNG", 120, 11, COLOR_BG, COLOR_09F, MC_DATUM);

    // 2. Khung thông báo vi phạm quá hạn (y = 26..92, h = 66)
    tft.fillRoundRect(10, 26, 220, 66, 6, COLOR_BG);
    tft.drawRoundRect(10, 26, 220, 66, 6, COLOR_09F);

    tftDriver.drawStringVN("QUÁ HẠN GỬI HÀNG!", 120, 37, COLOR_09F, COLOR_BG, MC_DATUM);

    char daysBuf[48];
    snprintf(daysBuf, sizeof(daysBuf), "Ngăn #%d - Quá hạn: %d ngày", _boxNumber, _overdueDays);
    tftDriver.drawStringVN(daysBuf, 120, 57, COLOR_TXT, COLOR_BG, MC_DATUM);

    tftDriver.drawStringVN("Đơn giá: 3.000 đ / ngày", 120, 77, COLOR_TXT, COLOR_BG, MC_DATUM);

    // 3. Khung quét QR nộp phụ phí để mở tủ (y = 96..210, h = 114 -> tăng mạnh diện tích cho QR bản cao)
    tft.fillRoundRect(10, 96, 220, 114, 6, COLOR_BG);
    tft.drawRoundRect(10, 96, 220, 114, 6, COLOR_09F);

    // Sinh mã QR VietQR phụ phí quá hạn
    uint32_t totalFee = (uint32_t)_overdueDays * _pricePerDay;
    char qrBuf[48];
    snprintf(qrBuf, sizeof(qrBuf), "VIETQR|OVERDUE|%lu|BOX%d", (unsigned long)totalFee, _boxNumber);
    tftDriver.drawQrCode(qrBuf, 16, 104, 2);

    // Thông tin số tiền bên phải mã QR (x = 118 để không đè khi QR mở rộng)
    tftDriver.drawStringVN("PHÍ QUÁ HẠN:", 118, 116, COLOR_TXT, COLOR_BG, ML_DATUM);

    // Tổng tiền to rõ
    char feeBuf[32];
    snprintf(feeBuf, sizeof(feeBuf), "%lu đ", (unsigned long)totalFee);
    tft.setTextSize(2);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(COLOR_09F, COLOR_BG);
    tft.drawString(feeBuf, 118, 144);

    tftDriver.drawStringVN("Quét QR để", 118, 174, COLOR_TXT, COLOR_BG, ML_DATUM);
    tftDriver.drawStringVN("thanh toán", 118, 192, COLOR_09F, COLOR_BG, ML_DATUM);

    // 4. Footer Tiếng Việt
    tftDriver.drawStringVN("[A] Thanh toán    [C] Quay lại", 120, 222, COLOR_09F, COLOR_BG, MC_DATUM);
}

void SceneOverdue::update() {
    if (!_deviceManager || !_sceneManager) return;

    KeypadDriver& keypad = _deviceManager->getKeypadDriver();
    if (keypad.hasKey()) {
        char key = keypad.getKey();
        Serial.printf("[OVERDUE] Phím bấm: '%c'\n", key);

        if (key == 'A' || key == 'D') {
            Serial.println(F("[OVERDUE] Phím A/D: Giả lập thanh toán phụ phí quá hạn thành công! -> Mở tủ lấy đồ"));
            _deviceManager->getBuzzerDriver().beep(150);
            _sceneManager->getSceneDoorGuide().setMode(SceneDoorGuide::Mode::PICKUP);
            _sceneManager->getSceneDoorGuide().setBoxIndex(_boxNumber - 1);
            _sceneManager->switchTo(SceneId::DOOR_GUIDE);
        } else if (key == 'C' || key == 'B' || key == '*') {
            Serial.println(F("[OVERDUE] Phím C/B: Quay về Menu"));
            _sceneManager->switchTo(SceneId::MAIN_MENU);
        }
    }
}

void SceneOverdue::exit() {}
