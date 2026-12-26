#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <U8g2_for_TFT_eSPI.h>

class TftDriver {
public:
    TftDriver();
    bool init(bool verbose = true);
    void setBrightness(uint8_t brightness);
    void showTestScreen();
    void showMessage(const char* title, const char* msg, uint16_t color = TFT_WHITE);
    void clear(uint16_t color = TFT_BLACK);
    bool isReady() const;

    TFT_eSPI& getTft();
    U8g2_for_TFT_eSPI& getU8f();

    // In chuỗi Tiếng Việt UTF-8 có dấu
    void drawStringVN(const char* text, int x, int y, uint16_t fgColor, uint16_t bgColor = 0x0000, 
                      uint8_t datum = MC_DATUM, const uint8_t* font = u8g2_font_unifont_t_vietnamese2);
    int getVNTextWidth(const char* text, const uint8_t* font = u8g2_font_unifont_t_vietnamese2);

    // UI Rendering methods for system scenes
    void renderBootScreen(int percent, const char* statusMsg = nullptr);
    void renderMainMenu(bool canRent = true);
    void renderIdleScreen(const String& timeStr, const String& dateStr, const String& netStatus);
    void updateIdleClock(const String& timeStr);
    void drawQrCode(const char* data, int x, int y, int scale = 2);
    void drawQrCodeMaximized(const char* data, int areaX, int areaY, int areaW, int areaH);

private:
    TFT_eSPI _tft;
    U8g2_for_TFT_eSPI _u8f;
    bool _isReady;
    uint8_t _brightness;
    int _lastBootPercent;
};
