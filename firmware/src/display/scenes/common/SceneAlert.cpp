#include "SceneAlert.h"
#include "../../../devices/TftDriver.h"

SceneAlert::SceneAlert() 
    : _tftDriver(nullptr),
      _errorMsg("Khoi tao that bai: He thong tam ngung hoat dong!") {}

void SceneAlert::init(TftDriver* tftDriver) {
    _tftDriver = tftDriver;
}

void SceneAlert::enter() {
    Serial.println(F("\n**********************************************"));
    Serial.println(F("[UI] Đang hiện màn hình Cảnh báo (SceneAlert)"));
    Serial.printf("[ALERT] %s\n", _errorMsg.c_str());
    Serial.println(F("**********************************************\n"));

    if (_tftDriver && _tftDriver->isReady()) {
        TFT_eSPI& tft = _tftDriver->getTft();

        static const uint16_t COLOR_BG  = TFT_BLACK; // 0x0000
        static const uint16_t COLOR_09F = 0x04DF;    // #0099ff
        static const uint16_t COLOR_TXT = TFT_WHITE; // 0xFFFF

        // 1. Nền đen toàn bộ màn hình
        tft.fillScreen(COLOR_BG);

        // 2. Khung viền ngoài
        tft.drawRect(2, 2, 236, 236, COLOR_09F);

        // 3. Header 09F
        tft.fillRect(6, 6, 228, 38, COLOR_09F);
        _tftDriver->drawStringVN("! CẢNH BÁO !", 120, 25, COLOR_BG, COLOR_09F, MC_DATUM);

        // 4. Tiêu đề phụ
        _tftDriver->drawStringVN("TẠM NGƯNG HOẠT ĐỘNG", 120, 60, COLOR_09F, COLOR_BG, MC_DATUM);

        // 5. Khung chứa chi tiết lỗi
        tft.drawRoundRect(10, 78, 220, 95, 4, COLOR_09F);

        // Vẽ từng dòng của errorMsg nếu có ký tự '\n'
        int yPos = 98;
        int startIdx = 0;
        int nextNewline = _errorMsg.indexOf('\n');
        while (nextNewline != -1 && yPos <= 155) {
            String line = _errorMsg.substring(startIdx, nextNewline);
            _tftDriver->drawStringVN(line.c_str(), 120, yPos, COLOR_TXT, COLOR_BG, MC_DATUM);
            yPos += 18;
            startIdx = nextNewline + 1;
            nextNewline = _errorMsg.indexOf('\n', startIdx);
        }
        if (startIdx < (int)_errorMsg.length() && yPos <= 155) {
            String lastLine = _errorMsg.substring(startIdx);
            _tftDriver->drawStringVN(lastLine.c_str(), 120, yPos, COLOR_TXT, COLOR_BG, MC_DATUM);
        }

        // 6. Hướng dẫn khắc phục ở Footer Tiếng Việt
        _tftDriver->drawStringVN("Kiểm tra dây nối / nguồn", 120, 192, COLOR_TXT, COLOR_BG, MC_DATUM);
        _tftDriver->drawStringVN("Nhấn Reset sau khi sửa lỗi", 120, 214, COLOR_09F, COLOR_BG, MC_DATUM);
    }
}

void SceneAlert::update() {}

void SceneAlert::exit() {}

void SceneAlert::setErrorMessage(const String& msg) {
    _errorMsg = msg;
}
