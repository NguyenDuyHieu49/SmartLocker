# SmartBox ESP32-S3 firmware

Firmware PlatformIO/Arduino đang chạy trên tủ thật. Backend giữ toàn bộ trạng
thái đơn hàng và trạng thái chiếm dụng; ESP32 điều khiển phần cứng, hiển thị giao
diện và báo trạng thái vật lý.

- Giao thức MQTT: [SMARTBOX_MQTT_SPECIFICATION.md](SMARTBOX_MQTT_SPECIFICATION.md)
- Giao diện màn hình: [docs/UI_SCENE_SPECIFICATION.md](docs/UI_SCENE_SPECIFICATION.md)
- API trang cấu hình của tủ: [docs/API_SPECIFICATION.md](docs/API_SPECIFICATION.md)

## Build và nạp

```bash
~/.platformio/penv/bin/pio run
~/.platformio/penv/bin/pio run --target upload
```

Nạp firmware không xóa cấu hình Wi-Fi/MQTT đã lưu trong bo.

## Cấu hình Wi-Fi và MQTT

Không ghi mật khẩu vào code. Vào Wi-Fi `SmartBox-Config-<ID>` do tủ phát, mở
`http://192.168.4.1` (hoặc IP của tủ trong mạng nội bộ), rồi nhập Wi-Fi và broker.

- ESP32-S3 chỉ bắt được Wi-Fi 2.4 GHz.
- Tủ và backend phải dùng chung một broker và cùng Device ID (`SB-001`).
- Firmware chưa hỗ trợ MQTT qua TLS (cổng 8883).

## Cảm biến cửa

`DOOR_SENSORS_ENABLED` trong `config/SystemConfig.h` hiện là `false` vì công tắc
cửa trên tủ đang hở mạch. Khi đó trạng thái cửa là **suy đoán, không phải đo thật**:

- Khách gửi/lấy hàng: báo mở cho tới khi khách bấm `A`.
- Admin/KTV mở: tự báo đã đóng sau 15 giây.

Chỉ dùng chế độ này để demo. Khi công tắc hoạt động, đổi thành `true` rồi nạp lại;
lúc khởi động, Serial Monitor in kết quả đo dây của từng công tắc.

## Phần cứng

GPIO nằm trong `config/PinConfig.h`.

| Thiết bị | Chân module | GPIO ESP32-S3 |
| --- | --- | ---: |
| PCA9685 + DS3231 | SDA / SCL | 8 / 9 |
| Công tắc ngăn 1..5 | Signal | 4, 5, 6, 7, 47 |
| Keypad | R1..R4 | 17, 18, 21, 38 |
| Keypad | C1..C4 | 39, 40, 41, 42 |
| TFT ST7789 | MOSI / SCLK | 11 / 12 |
| TFT ST7789 | CS / DC / RST / BL | 10 / 2 / 14 / 15 |
| Buzzer chủ động | Signal | 16 |

PCA9685 dùng địa chỉ `0x40`, DS3231 dùng `0x68`. Thiếu DS3231 thì tủ vẫn chạy và
lấy giờ từ Internet. Công tắc nối signal xuống GND khi cửa đóng. Servo phải dùng
nguồn 5 V riêng đủ dòng và chung GND với ESP32.
