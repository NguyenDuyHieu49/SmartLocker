#include "TftDriver.h"
#include "PinConfig.h"
#include <qrcode.h>

// Màu sắc giao diện (Chủ đạo: 09f, Đen, Trắng)
static const uint16_t COLOR_BG    = TFT_BLACK; // 0x0000
static const uint16_t COLOR_09F   = 0x04DF;    // #0099ff
static const uint16_t COLOR_WHITE = TFT_WHITE; // 0xFFFF

TftDriver::TftDriver() : _tft(), _isReady(false), _brightness(255), _lastBootPercent(-1) {}

bool TftDriver::init(bool verbose) {
    if (verbose) {
        Serial.println(F("[TFT] Bắt đầu khởi tạo màn hình ST7789 SPI (240x240)..."));
        Serial.printf("[TFT] Cấu hình chân: MOSI=%d, SCLK=%d, CS=%d, DC=%d, RST=%d, BL=%d\n",
                      PIN_TFT_MOSI, PIN_TFT_SCLK, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST, PIN_TFT_BL);
    }

    // Kiểm tra cấu hình chân cơ bản
    if (PIN_TFT_MOSI < 0 || PIN_TFT_SCLK < 0 || PIN_TFT_CS < 0 || PIN_TFT_DC < 0) {
        if (verbose) {
            Serial.println(F("[TFT] LỖI: Cấu hình chân SPI màn hình không hợp lệ!"));
        }
        _isReady = false;
        return false;
    }

    // 1. TẮT ĐÈN NỀN NGAY ĐẦU TIÊN để màn hình hoàn toàn đen, không lộ khung hình cũ trong GRAM
    if (PIN_TFT_BL >= 0) {
        pinMode(PIN_TFT_BL, OUTPUT);
        digitalWrite(PIN_TFT_BL, LOW);
        analogWrite(PIN_TFT_BL, 0); // Đèn nền tắt hoàn toàn
    }

    // 2. Thiết lập chân CS, DC và thực hiện Hardware Reset cho màn hình
    pinMode(PIN_TFT_CS, OUTPUT);
    digitalWrite(PIN_TFT_CS, HIGH);

    pinMode(PIN_TFT_DC, OUTPUT);
    digitalWrite(PIN_TFT_DC, HIGH);

    if (PIN_TFT_RST >= 0) {
        pinMode(PIN_TFT_RST, OUTPUT);
        digitalWrite(PIN_TFT_RST, HIGH);
        delay(10);
        digitalWrite(PIN_TFT_RST, LOW);   // Kéo RST xuống LOW để reset cứng IC ST7789
        delay(40);
        digitalWrite(PIN_TFT_RST, HIGH);  // Kéo RST lên HIGH
        delay(100);                       // Chờ IC ST7789 ổn định sau reset
    }

    // 3. Khởi tạo driver TFT_eSPI
    _tft.init();
    _tft.setRotation(0);      // 0 = Chuẩn đứng 240x240
    _tft.invertDisplay(true); // ST7789 IPS thường cần invertDisplay(true) để màu sắc chuẩn

    // Khởi tạo font engine U8g2 cho Tiếng Việt
    _u8f.begin(_tft);
    _u8f.setFontMode(1);
    _u8f.setFontDirection(0);

    // 4. Ngắt hiển thị màn hình LCD ngay lập tức (Display OFF) để chống lộ khung hình cũ
    _tft.writecommand(0x28);  // DISPOFF: Tắt hoàn toàn việc xuất pixel lên tấm nền LCD

    // 5. Xóa sạch bộ nhớ đệm GRAM thành màu đen
    _tft.fillScreen(COLOR_BG);

    // 6. Hiển thị màn hình boot ban đầu (0%) vào GRAM trong lúc màn hình vẫn đang DISPOFF
    _isReady = true;
    _lastBootPercent = -1;
    renderBootScreen(0, "Khởi tạo hệ thống...");

    // 7. Đánh thức IC màn hình và BẬT hiển thị (Display ON)
    _tft.writecommand(0x11);  // SLPOUT
    delay(50);
    _tft.writecommand(0x29);  // DISPON: Bật hiển thị (lúc này GRAM đã là màn hình Boot)
    delay(20);

    // 8. BẬT ĐÈN NỀN sáng lên sau khi hình ảnh Boot đã sẵn sàng 100%
    setBrightness(255);

    if (verbose) {
        Serial.println(F("[TFT] Khởi tạo THÀNH CÔNG! Đã nạp giao diện đồ họa lên màn hình."));
    }
    return true;
}

U8g2_for_TFT_eSPI& TftDriver::getU8f() {
    return _u8f;
}

void TftDriver::drawStringVN(const char* text, int x, int y, uint16_t fgColor, uint16_t bgColor, uint8_t datum, const uint8_t* font) {
    if (!_isReady || !text || strlen(text) == 0) return;
    _u8f.setFont(font);
    _u8f.setFontMode(1); // 1 = Transparent (không đè ô chữ nhật lên nền bo cong)
    _u8f.setForegroundColor(fgColor);
    _u8f.setBackgroundColor(bgColor);

    int textW = _u8f.getUTF8Width(text);
    int ascent = _u8f.getFontAscent();
    int descent = _u8f.getFontDescent(); // số âm (vd -2)

    int curX = x;
    int curY = y;

    switch (datum) {
        case MC_DATUM: // Middle-Center
            curX = x - textW / 2;
            curY = y + ascent / 2;
            break;
        case ML_DATUM: // Middle-Left
            curX = x;
            curY = y + ascent / 2;
            break;
        case MR_DATUM: // Middle-Right
            curX = x - textW;
            curY = y + ascent / 2;
            break;
        case TC_DATUM: // Top-Center
            curX = x - textW / 2;
            curY = y + ascent;
            break;
        case TL_DATUM: // Top-Left
            curX = x;
            curY = y + ascent;
            break;
        case TR_DATUM: // Top-Right
            curX = x - textW;
            curY = y + ascent;
            break;
        case BC_DATUM: // Bottom-Center
            curX = x - textW / 2;
            curY = y + descent;
            break;
        case BL_DATUM: // Bottom-Left
            curX = x;
            curY = y + descent;
            break;
        default:
            curX = x;
            curY = y;
            break;
    }

    _u8f.drawUTF8(curX, curY, text);
}

int TftDriver::getVNTextWidth(const char* text, const uint8_t* font) {
    if (!text || strlen(text) == 0) return 0;
    _u8f.setFont(font);
    return _u8f.getUTF8Width(text);
}

void TftDriver::setBrightness(uint8_t brightness) {
    _brightness = brightness;
    if (PIN_TFT_BL >= 0) {
        analogWrite(PIN_TFT_BL, brightness);
    }
}

void TftDriver::clear(uint16_t color) {
    if (!_isReady) return;
    _tft.fillScreen(color);
}

void TftDriver::renderBootScreen(int percent, const char* statusMsg) {
    if (!_isReady) return;
    percent = constrain(percent, 0, 100);

    // Vẽ toàn bộ khung nền và tiêu đề ở lần đầu hoặc khi percent == 0
    if (_lastBootPercent < 0 || percent == 0) {
        _tft.fillScreen(COLOR_BG);

        // Khung viền ngoài
        _tft.drawRect(2, 2, 236, 236, COLOR_09F);

        // Header
        _tft.fillRect(6, 6, 228, 38, COLOR_09F);
        _tft.setTextColor(COLOR_BG, COLOR_09F);
        _tft.setTextDatum(MC_DATUM);
        _tft.setTextSize(2);
        _tft.drawString("SMARTBOX 24/7", 120, 25);

        // Phụ đề Tiếng Việt
        drawStringVN("TỦ GỬI ĐỒ THÔNG MINH", 120, 65, COLOR_09F, COLOR_BG, MC_DATUM);

        // Biểu tượng / Trạng thái
        _tft.setTextColor(COLOR_WHITE, COLOR_BG);
        _tft.drawString("Đang khởi tạo...", 120, 85);

        // Khung ngoài của thanh tiến trình
        _tft.drawRoundRect(18, 128, 204, 24, 4, COLOR_WHITE);
        _tft.drawRoundRect(19, 129, 202, 22, 3, COLOR_09F);
        _tft.fillRect(21, 131, 198, 18, COLOR_BG);
    }

    // Vẽ thanh tiến trình bên trong
    const int maxBarWidth = 198;
    int filledWidth = (percent * maxBarWidth) / 100;
    if (filledWidth > 0) {
        _tft.fillRect(21, 131, filledWidth, 18, COLOR_09F);
    }

    // Cập nhật số % tiến trình
    _tft.fillRect(70, 105, 100, 20, COLOR_BG);
    _tft.setTextColor(COLOR_09F, COLOR_BG);
    _tft.setTextDatum(MC_DATUM);
    _tft.setTextSize(2);
    char pctBuf[16];
    snprintf(pctBuf, sizeof(pctBuf), "%d%%", percent);
    _tft.drawString(pctBuf, 120, 115);

    // Cập nhật thông điệp trạng thái bên dưới
    if (statusMsg) {
        _tft.fillRect(10, 160, 220, 26, COLOR_BG);
        drawStringVN(statusMsg, 120, 172, COLOR_WHITE, COLOR_BG, MC_DATUM);
    }

    // Footer Tiếng Việt
    drawStringVN("Vui lòng đợi giây lát...", 120, 215, COLOR_WHITE, COLOR_BG, MC_DATUM);

    _lastBootPercent = percent;
}

void TftDriver::renderMainMenu(bool canRent) {
    if (!_isReady) return;

    _tft.fillScreen(COLOR_BG);

    // 1. Header Bar 09F (giảm 3/4 còn 22px)
    _tft.fillRect(0, 0, 240, 22, COLOR_09F);
    _tft.setTextColor(COLOR_BG, COLOR_09F);
    _tft.setTextDatum(MC_DATUM);
    _tft.setTextSize(2);
    _tft.drawString("SMARTBOX 24/7", 120, 11);

    // 2. Card 1: THUÊ TỦ (GỬI ĐỒ)
    int cardH = 46;
    int cardW = 220;
    int cardX = 10;

    int card1Y = 30;
    _tft.fillRoundRect(cardX, card1Y, cardW, cardH, 5, COLOR_BG);
    _tft.drawRoundRect(cardX, card1Y, cardW, cardH, 5, canRent ? COLOR_09F : COLOR_WHITE);

    // Badge phím [1]
    if (canRent) {
        _tft.fillRoundRect(cardX + 4, card1Y + 5, 36, 36, 4, COLOR_09F);
        _tft.setTextColor(COLOR_BG, COLOR_09F);
    } else {
        _tft.drawRoundRect(cardX + 4, card1Y + 5, 36, 36, 4, COLOR_WHITE);
        _tft.setTextColor(COLOR_WHITE, COLOR_BG);
    }
    _tft.setTextDatum(MC_DATUM);
    _tft.setTextSize(2);
    _tft.drawString("1", cardX + 22, card1Y + 23);

    drawStringVN("THUÊ TỦ", cardX + 48, card1Y + 13, COLOR_WHITE, COLOR_BG, ML_DATUM);
    drawStringVN(canRent ? "Gửi đồ vào tủ" : "[HẾT TỦ TRỐNG]", cardX + 48, card1Y + 31, canRent ? COLOR_09F : COLOR_WHITE, COLOR_BG, ML_DATUM);

    // 3. Card 2: NHẬN ĐỒ
    int card2Y = 82;
    _tft.fillRoundRect(cardX, card2Y, cardW, cardH, 5, COLOR_BG);
    _tft.drawRoundRect(cardX, card2Y, cardW, cardH, 5, COLOR_09F);

    _tft.fillRoundRect(cardX + 4, card2Y + 5, 36, 36, 4, COLOR_09F);
    _tft.setTextColor(COLOR_BG, COLOR_09F);
    _tft.setTextDatum(MC_DATUM);
    _tft.setTextSize(2);
    _tft.drawString("2", cardX + 22, card2Y + 23);

    drawStringVN("NHẬN ĐỒ", cardX + 48, card2Y + 13, COLOR_WHITE, COLOR_BG, ML_DATUM);
    drawStringVN("Nhập mã OTP", cardX + 48, card2Y + 31, COLOR_09F, COLOR_BG, ML_DATUM);

    // 4. Card 3: HƯỚNG DẪN
    int card3Y = 134;
    _tft.fillRoundRect(cardX, card3Y, cardW, cardH, 5, COLOR_BG);
    _tft.drawRoundRect(cardX, card3Y, cardW, cardH, 5, COLOR_09F);

    _tft.fillRoundRect(cardX + 4, card3Y + 5, 36, 36, 4, COLOR_09F);
    _tft.setTextColor(COLOR_BG, COLOR_09F);
    _tft.setTextDatum(MC_DATUM);
    _tft.setTextSize(2);
    _tft.drawString("3", cardX + 22, card3Y + 23);

    drawStringVN("HƯỚNG DẪN", cardX + 48, card3Y + 12, COLOR_WHITE, COLOR_BG, ML_DATUM);
    drawStringVN("Xem HD & Bảng giá", cardX + 48, card3Y + 30, COLOR_09F, COLOR_BG, ML_DATUM);

    // 5. Hotline CSKH & Footer
    drawStringVN("Hotline hỗ trợ: 1234 5678", 120, 198, COLOR_09F, COLOR_BG, MC_DATUM);
    drawStringVN("[1..3] Chọn chức năng", 120, 222, COLOR_WHITE, COLOR_BG, MC_DATUM);
}

void TftDriver::drawQrCode(const char* data, int x, int y, int scale) {

    if (!_isReady || !data || strlen(data) == 0) return;

    QRCode qrcode;

    uint8_t version = 3;

    int len = strlen(data);

    if (len > 35) version = 5;

    if (len > 70) version = 7;

    if (len > 110) version = 9;

    if (len > 150) version = 12;

    if (len > 220) version = 15;



    while (version <= 20) {

        uint16_t bufSize = qrcode_getBufferSize(version);

        uint8_t* qrcodeData = (uint8_t*)malloc(bufSize);

        if (!qrcodeData) return;



        if (qrcode_initText(&qrcode, qrcodeData, version, ECC_LOW, data) == 0) {

            int margin = 4;

            int qrTotal = qrcode.size * scale + margin * 2;

            _tft.fillRect(x - margin, y - margin, qrTotal, qrTotal, TFT_WHITE);



            for (uint8_t r = 0; r < qrcode.size; r++) {

                for (uint8_t c = 0; c < qrcode.size; c++) {

                    if (qrcode_getModule(&qrcode, c, r)) {

                        _tft.fillRect(x + c * scale, y + r * scale, scale, scale, TFT_BLACK);

                    }

                }

            }

            free(qrcodeData);

            break;

        }

        free(qrcodeData);

        version += 2;

    }

}



void TftDriver::drawQrCodeMaximized(const char* data, int areaX, int areaY, int areaW, int areaH) {

    if (!_isReady || !data || strlen(data) == 0) return;

    QRCode qrcode;

    uint8_t version = 3;

    int len = strlen(data);

    if (len > 35) version = 5;

    if (len > 70) version = 7;

    if (len > 110) version = 9;

    if (len > 150) version = 12;

    if (len > 220) version = 15;



    while (version <= 24) {

        uint16_t bufSize = qrcode_getBufferSize(version);

        uint8_t* qrcodeData = (uint8_t*)malloc(bufSize);

        if (!qrcodeData) return;



        if (qrcode_initText(&qrcode, qrcodeData, version, ECC_LOW, data) == 0) {

            _tft.fillRect(areaX, areaY, areaW, areaH, TFT_WHITE);



            int maxAllowed = min(areaW - 8, areaH - 8);

            int scale = maxAllowed / qrcode.size;

            if (scale < 1) scale = 1;



            int qrW = qrcode.size * scale;

            int x = areaX + (areaW - qrW) / 2;

            int y = areaY + (areaH - qrW) / 2;



            for (uint8_t r = 0; r < qrcode.size; r++) {

                for (uint8_t c = 0; c < qrcode.size; c++) {

                    if (qrcode_getModule(&qrcode, c, r)) {

                        _tft.fillRect(x + c * scale, y + r * scale, scale, scale, TFT_BLACK);

                    }

                }

            }

            free(qrcodeData);

            break;

        }

        free(qrcodeData);

        version += 2;

    }

}
void TftDriver::renderIdleScreen(const String& timeStr, const String& dateStr, const String& netStatus) {
    if (!_isReady) return;

    _tft.fillScreen(COLOR_BG);

    // 1. Status Bar trên cùng (WiFi / SoftAP)
    _tft.fillRect(0, 0, 240, 22, COLOR_BG);
    _tft.drawFastHLine(0, 22, 240, COLOR_09F);
    _tft.setTextColor(COLOR_09F, COLOR_BG);
    _tft.setTextDatum(MC_DATUM);
    _tft.setTextSize(1);
    _tft.drawString(netStatus.length() > 0 ? netStatus.c_str() : "WiFi: SmartBox SoftAP", 120, 11);

    // 2. Hộp đồng hồ chính (Center Card)
    _tft.drawRoundRect(10, 30, 220, 130, 6, COLOR_09F);

    // Giờ : Phút : Giây lớn
    updateIdleClock(timeStr);

    // Ngày tháng năm
    _tft.setTextColor(COLOR_WHITE, COLOR_BG);
    _tft.setTextDatum(MC_DATUM);
    _tft.setTextSize(2);
    _tft.drawString(dateStr.length() > 0 ? dateStr.c_str() : "2026-10-17", 120, 125);

    // 4. Banner hướng dẫn mở khóa Tiếng Việt
    _tft.fillRoundRect(14, 195, 212, 34, 4, COLOR_BG);
    _tft.drawRoundRect(14, 195, 212, 34, 4, COLOR_09F);
    drawStringVN("BẤM PHÍM BẤT KỲ", 120, 212, COLOR_09F, COLOR_BG, MC_DATUM);
}

void TftDriver::updateIdleClock(const String& timeStr) {
    if (!_isReady) return;

    // Chỉ xóa và vẽ lại khu vực đồng hồ để không bị chớp màn hình (anti-flicker)
    _tft.fillRect(20, 65, 200, 38, COLOR_BG);
    _tft.setTextColor(COLOR_09F, COLOR_BG);
    _tft.setTextDatum(MC_DATUM);
    _tft.setTextSize(3);
    _tft.drawString(timeStr.length() > 0 ? timeStr.c_str() : "00:00:00", 120, 84);
}

void TftDriver::showTestScreen() {
    renderBootScreen(100, "Hoàn tất khởi động!");
}

void TftDriver::showMessage(const char* title, const char* msg, uint16_t color) {
    if (!_isReady) return;
    _tft.fillScreen(COLOR_BG);
    _tft.drawRect(2, 2, 236, 236, color);
    drawStringVN(title, 120, 60, color, COLOR_BG, MC_DATUM);
    drawStringVN(msg, 120, 120, COLOR_WHITE, COLOR_BG, MC_DATUM);
}

bool TftDriver::isReady() const {
    return _isReady;
}

TFT_eSPI& TftDriver::getTft() {
    return _tft;
}
