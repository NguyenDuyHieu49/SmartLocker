#include "SceneBoxSelect.h"
#include "../../SceneManager.h"
#include "../../../devices/DeviceManager.h"

static const uint16_t COLOR_BG  = TFT_BLACK; // 0x0000
static const uint16_t COLOR_09F = 0x04DF;    // #0099ff
static const uint16_t COLOR_TXT = TFT_WHITE; // 0xFFFF

SceneBoxSelect::SceneBoxSelect() 
    : _sceneManager(nullptr), _deviceManager(nullptr), _selectedSize(1) {}

void SceneBoxSelect::init(SceneManager* sceneManager, DeviceManager* deviceManager) {
    _sceneManager = sceneManager;
    _deviceManager = deviceManager;
}

void SceneBoxSelect::enter() {
    Serial.println(F("\n=============================================="));
    Serial.println(F("[UI] Đang hiện màn hình Chọn kích cỡ tủ"));
    Serial.println(F("==============================================\n"));

    _selectedSize = 1;
    renderScreen();
}

void SceneBoxSelect::renderScreen() {
    if (!_deviceManager) return;
    TftDriver& tftDriver = _deviceManager->getTftDriver();
    TFT_eSPI& tft = tftDriver.getTft();

    // 1. Nền màn hình đen
    tft.fillScreen(COLOR_BG);

    // 2. Header Bar 09F (giảm 3/4 còn 24px)
    tft.fillRect(0, 0, 240, 24, COLOR_09F);
    tftDriver.drawStringVN("CHỌN KÍCH CỠ TỦ", 120, 12, COLOR_BG, COLOR_09F, MC_DATUM);

    // 3. Danh sách 3 kích cỡ
    struct BoxSizeOption {
        const char* key;
        const char* name;
        const char* dim;
    };
    static const BoxSizeOption options[3] = {
        { "1", "CỠ BÉ",  "10 x 10 x 10" },
        { "2", "CỠ VỪA", "20 x 10 x 10" },
        { "3", "CỠ LỚN", "30 x 10 x 10" }
    };

    int startY = 34;
    int cardH = 54;
    int spacing = 6;

    for (int i = 0; i < 3; ++i) {
        int cardY = startY + i * (cardH + spacing);
        bool isSelected = (_selectedSize == (uint8_t)(i + 1));

        if (isSelected) {
            // Card được chọn: Nền màu 09F, chữ đen
            tft.fillRoundRect(10, cardY, 220, cardH, 6, COLOR_09F);

            // Badge phím: Nền đen, chữ trắng
            tft.fillRoundRect(16, cardY + 7, 38, 38, 4, COLOR_BG);
            tft.setTextColor(COLOR_TXT, COLOR_BG);
            tft.setTextDatum(MC_DATUM);
            tft.setTextSize(2);
            tft.drawString(options[i].key, 35, cardY + 26);

            // Tên cỡ Tiếng Việt
            tftDriver.drawStringVN(options[i].name, 64, cardY + 14, COLOR_BG, COLOR_09F, ML_DATUM);

            // Kích thước font to rõ (TFT size 2)
            tft.setTextDatum(ML_DATUM);
            tft.setTextColor(COLOR_BG, COLOR_09F);
            tft.setTextSize(2);
            tft.drawString(options[i].dim, 64, cardY + 36);
        } else {
            // Card không chọn: Nền đen, viền trắng, chữ trắng
            tft.fillRoundRect(10, cardY, 220, cardH, 6, COLOR_BG);
            tft.drawRoundRect(10, cardY, 220, cardH, 6, COLOR_TXT);

            // Badge phím: Viền trắng, chữ trắng
            tft.drawRoundRect(16, cardY + 7, 38, 38, 4, COLOR_TXT);
            tft.setTextColor(COLOR_TXT, COLOR_BG);
            tft.setTextDatum(MC_DATUM);
            tft.setTextSize(2);
            tft.drawString(options[i].key, 35, cardY + 26);

            // Tên cỡ Tiếng Việt
            tftDriver.drawStringVN(options[i].name, 64, cardY + 14, COLOR_TXT, COLOR_BG, ML_DATUM);

            // Kích thước font to rõ (TFT size 2, màu 09F)
            tft.setTextDatum(ML_DATUM);
            tft.setTextColor(COLOR_09F, COLOR_BG);
            tft.setTextSize(2);
            tft.drawString(options[i].dim, 64, cardY + 36);
        }
    }

    // 4. Footer Tiếng Việt (không bị tràn màn hình)
    tftDriver.drawStringVN("[A] Xác nhận    [C] Quay lại", 120, 222, COLOR_09F, COLOR_BG, MC_DATUM);
}

void SceneBoxSelect::update() {
    if (!_deviceManager || !_sceneManager) return;

    KeypadDriver& keypad = _deviceManager->getKeypadDriver();
    if (keypad.hasKey()) {
        char key = keypad.getKey();
        Serial.printf("[BOX_SELECT] Phím bấm: '%c'\n", key);

        if (key == '1') {
            _selectedSize = 1;
            Serial.println(F("[BOX_SELECT] Đang chọn: BÉ (10x10x10)"));
            renderScreen();
        } else if (key == '2') {
            _selectedSize = 2;
            Serial.println(F("[BOX_SELECT] Đang chọn: VỪA (20x10x10)"));
            renderScreen();
        } else if (key == '3') {
            _selectedSize = 3;
            Serial.println(F("[BOX_SELECT] Đang chọn: LỚN (30x10x10)"));
            renderScreen();
        } else if (key == 'A' || key == '#') {
            BoxSize chosenSize = BoxSize::SMALL;
            if (_selectedSize == 2) chosenSize = BoxSize::MEDIUM;
            else if (_selectedSize == 3) chosenSize = BoxSize::LARGE;

            Serial.printf("[BOX_SELECT] Phím A: Đã XÁC NHẬN kích cỡ tủ: %d\n", _selectedSize);
            _sceneManager->getRentOrder().size = chosenSize;
            _sceneManager->getSceneLoading().setMode(LoadingMode::CHECK_BOX);
            _sceneManager->switchTo(SceneId::LOADING);
        } else if (key == 'C' || key == 'B' || key == '*') {
            Serial.println(F("[BOX_SELECT] Phím C/B: Huỷ chọn -> Quay về Menu"));
            _sceneManager->switchTo(SceneId::MAIN_MENU);
        }
    }
}

void SceneBoxSelect::exit() {}
