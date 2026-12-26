#include "RtcDriver.h"
#include "SystemConfig.h"
#include "PinConfig.h"
#include <Wire.h>
#include <time.h>
#include <sys/time.h>

namespace {
constexpr long VIETNAM_UTC_OFFSET_SEC = 7 * 3600;
constexpr time_t MIN_VALID_EPOCH = 1704067200; // 2024-01-01, nhỏ hơn nghĩa là NTP chưa đồng bộ

bool systemTimeValid() { return time(nullptr) >= MIN_VALID_EPOCH; }
}  // namespace

RtcDriver::RtcDriver() : _isReady(false) {}

bool RtcDriver::init(bool verbose) {
    if (verbose) Serial.print(F("[RTC] Đang khởi tạo DS3231 (I2C 0x68)... "));
    
    if (!_rtc.begin()) {
        Serial.println(F("[RTC] THẤT BẠI! Không tìm thấy DS3231. Kiểm tra dây SDA/SCL."));
        _isReady = false;
        return false;
    }
    
    _isReady = true;

    // 1. Kích hoạt bộ tạo dao động thạch anh (Clear bit 7 EOSC ở thanh ghi 0x0E)
    Wire.beginTransmission(0x68);
    Wire.write(0x0E); // Control Register
    Wire.endTransmission(false);
    Wire.requestFrom((uint8_t)0x68, (uint8_t)1);
    if (Wire.available()) {
        uint8_t ctl = Wire.read();
        ctl &= ~0x80; // EOSC = 0 (Kích hoạt bộ dao động thạch anh)
        Wire.beginTransmission(0x68);
        Wire.write(0x0E);
        Wire.write(ctl);
        Wire.endTransmission();
    }

    // 2. Xóa cờ báo dừng dao động (Clear bit 7 OSF ở thanh ghi 0x0F)
    Wire.beginTransmission(0x68);
    Wire.write(0x0F); // Status Register
    Wire.endTransmission(false);
    Wire.requestFrom((uint8_t)0x68, (uint8_t)1);
    if (Wire.available()) {
        uint8_t stat = Wire.read();
        stat &= ~0x80; // OSF = 0 (Xóa cờ báo ngắt dao động)
        Wire.beginTransmission(0x68);
        Wire.write(0x0F);
        Wire.write(stat);
        Wire.endTransmission();
    }

    DateTime compileTime = DateTime(F(__DATE__), F(__TIME__));
    DateTime now = _rtc.now();
    if (_rtc.lostPower() || now.year() < 2024 || now.unixtime() < compileTime.unixtime()) {
        if (verbose) Serial.println(F("[RTC] Giờ cũ hơn thời điểm biên dịch hoặc mất nguồn, cập nhật giờ biên dịch mới nhất!"));
        _rtc.adjust(compileTime);
        now = _rtc.now();
    }
    
    // Đặt giờ hệ thống theo RTC: timestamp sự kiện gửi server phải là giờ thật, nếu là uptime
    // thì sẽ trùng nhau giữa các lần khởi động và bị server bỏ qua như sự kiện lặp
    struct timeval tv = {};
    tv.tv_sec = (time_t)now.unixtime() - VIETNAM_UTC_OFFSET_SEC;
    settimeofday(&tv, nullptr);

    if (verbose) {
        Serial.printf("THÀNH CÔNG! Giờ hiện tại: %04d-%02d-%02d %02d:%02d:%02d\n",
                      now.year(), now.month(), now.day(),
                      now.hour(), now.minute(), now.second());
    }
    return true;
}

uint32_t RtcDriver::getEpochTime() {
    // DS3231 lưu giờ Việt Nam -> trả về cùng quy ước
    if (!_isReady) return systemTimeValid() ? (uint32_t)(time(nullptr) + VIETNAM_UTC_OFFSET_SEC) : 0;
    return _rtc.now().unixtime();
}

String RtcDriver::getFormattedDateTime() {
    if (!isRunning()) return "1970-01-01 00:00:00";
    DateTime now = _isReady ? _rtc.now() : DateTime(getEpochTime());
    char buf[24];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d",
             now.year(), now.month(), now.day(),
             now.hour(), now.minute(), now.second());
    return String(buf);
}

void RtcDriver::setDateTime(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second) {
    if (!_isReady) return;
    _rtc.adjust(DateTime(year, month, day, hour, minute, second));
    Serial.printf("[RTC] Đã cập nhật giờ: %04d-%02d-%02d %02d:%02d:%02d\n", year, month, day, hour, minute, second);
}

void RtcDriver::syncFromNtp(uint32_t ntpEpoch) {
    if (!_isReady) return;
    _rtc.adjust(DateTime(ntpEpoch));
    Serial.printf("[RTC] Đã đồng bộ giờ từ NTP (Epoch: %u)\n", ntpEpoch);
}

bool RtcDriver::isRunning() {
    return _isReady || systemTimeValid();
}

void RtcDriver::startNtpFallback() {
    if (_isReady) return;
    configTime(VIETNAM_UTC_OFFSET_SEC, 0, "pool.ntp.org", "time.google.com");
    Serial.println(F("[RTC] Không có DS3231 -> đồng bộ giờ qua NTP khi có Internet."));
}
