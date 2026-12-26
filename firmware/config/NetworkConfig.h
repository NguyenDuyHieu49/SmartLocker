#pragma once

// ==========================================
// NETWORK CONFIGURATION & CREDENTIALS
// ==========================================

// WiFi Default Credentials
constexpr const char* DEFAULT_WIFI_SSID = "Your_WiFi_SSID";
constexpr const char* DEFAULT_WIFI_PASS = "Your_WiFi_Password";

// Access Point (AP) Fallback Mode
constexpr const char* AP_SSID = "SmartBox-AP";
constexpr const char* AP_PASS = "12345678";

// MQTT Broker Configuration
constexpr const char* MQTT_BROKER      = "192.168.1.64";
constexpr int         MQTT_PORT        = 1883;
constexpr const char* MQTT_USER        = "";
constexpr const char* MQTT_PASS        = "";
constexpr const char* MQTT_CLIENT_ID   = "ESP32_SmartBox";
constexpr const char* DEVICE_ID        = "SB-001";
constexpr uint16_t    MQTT_BUFFER_SIZE = 1024;
constexpr uint32_t    MQTT_RETRY_MS    = 5000;
