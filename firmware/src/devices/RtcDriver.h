#pragma once
#include <Arduino.h>
#include <RTClib.h>

class RtcDriver {
public:
    RtcDriver();
    bool init(bool verbose = true);
    
    // Đọc thời gian
    uint32_t getEpochTime();
    String getFormattedDateTime(); // "YYYY-MM-DD HH:MM:SS"
    
    // Cài đặt / đồng bộ thời gian
    void setDateTime(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second);
    void syncFromNtp(uint32_t ntpEpoch);
    
    // true khi có giờ hợp lệ (từ DS3231 hoặc từ NTP nếu thiếu DS3231)
    bool isRunning();

    // Lấy giờ Internet khi không có DS3231. Chỉ gọi sau khi đã khởi tạo mạng.
    void startNtpFallback();

private:
    RTC_DS3231 _rtc;
    bool _isReady;
};
