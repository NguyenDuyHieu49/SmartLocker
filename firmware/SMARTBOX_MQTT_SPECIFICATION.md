# TÀI LIỆU ĐẶC TẢ GIAO TIẾP MQTT HỆ THỐNG SMARTBOX (PHASE 1 MVP)

> **Dành cho:** Đội ngũ phát triển Backend / Server  
> **Phiên bản:** Phase 1 MVP  
> **Thiết bị:** ESP32-S3 SmartBox (5 ngăn ngoại vi: 4 ngăn cho thuê + 1 ngăn kỹ thuật)  
> **Broker mặc định:** `broker.emqx.io:1883` (Topic Prefix: `smartbox/{device_id}/...`, ví dụ: `smartbox/SB-001/...`)

---

## 1. NGUYÊN TẮC HỆ THỐNG & PHÂN ĐỊNH TRÁCH NHIỆM

1. **Server là Bộ não điều phối trung tâm (Master Controller)**:
   - Quản lý cơ sở dữ liệu đơn hàng, người dùng, thời gian lưu kho và trạng thái tủ.
   - Tính tổng phí lưu trữ (phí cơ bản và phần phát sinh theo thời gian); người nhận thanh toán trước khi lấy hàng.
   - Khởi tạo mã thanh toán VietQR / MoMo và xác minh webhook thanh toán.
   - Điều khiển màn hình hiển thị trên ESP32 qua topic `cmd/ui`.
   - Ra lệnh mở servo qua topic `cmd/unlock`.

2. **ESP32 là Trạm điều khiển phần cứng (Smart Terminal)**:
   - Tự quản lý và quét các ngoại vi phần cứng: 5 công tắc hành trình, 5 servo SG90 qua PCA9685, bàn phím ma trận 4x4, còi buzzer, màn hình màu ST7789 (240x240) và RTC DS3231.
   - Chuyển đổi Scene giao diện đồ họa tiếng Việt có dấu theo lệnh `cmd/ui` từ server.
   - Tự sinh hình ảnh mã QR động VietQR từ chuỗi `qr_code` / `qr_data` của server ngay trên chip vi điều khiển.
   - Phát âm thanh buzzer báo hiệu (bíp phím, cảnh báo kẹt cửa, còi báo động quá 3 phút chưa đóng cửa, giai điệu hoàn thành 4 nốt).

3. **Quy tắc bộ nhớ Flash (QUAN TRỌNG)**:
   - ESP32 **tuyệt đối KHÔNG lưu trạng thái từng tủ (occupied/order) vào Flash NVS** để tránh làm chai bộ nhớ Flash của chip khi khách đóng mở liên tục và tránh sai lệch dữ liệu sau khi mất điện / reboot.
   - Trạng thái ngăn tủ (`occupied`, `empty`, `order_status`) do Server và Database quản lý 100%.

---

## 2. QUY CHUẨN PHẦN CỨNG TỦ (HARDWARE MAPPING)

Hệ thống có **5 kênh ngoại vi vật lý** (được đánh số index từ `0` đến `4` trong code, tương ứng ngăn 1 đến ngăn 5 trên mặt tủ):

| Kênh Index | Số thứ tự trên tủ | Chức năng | Kích thước chuẩn | Ghi chú |
| :---: | :---: | :--- | :---: | :--- |
| **0** | **Ngăn 1** | Ngăn cho khách thuê | **S** (Bé: 10x10x10) | Mở bằng servo kênh 0, switch kênh 0 |
| **1** | **Ngăn 2** | Ngăn cho khách thuê | **S** (Bé: 10x10x10) | Mở bằng servo kênh 1, switch kênh 1 |
| **2** | **Ngăn 3** | Ngăn cho khách thuê | **M** (Vừa: 20x10x10) | Mở bằng servo kênh 2, switch kênh 2 |
| **3** | **Ngăn 4** | Ngăn cho khách thuê | **S** (Bé: 10x10x10) | Mở bằng servo kênh 3, switch kênh 3 |
| **4** | **Cửa Kỹ Thuật** | **Khoang kỹ thuật** | **TECH** (Kỹ thuật) | **Chỉ dành cho KTV / Admin**, chứa nguồn, pin, bo mạch. **Không dùng cho thuê!** |

*Quy cách dữ liệu đầu vào trên bàn phím:*
- **Số điện thoại**: 10 chữ số (bắt đầu bằng `0`).
- **Mã OTP nhận đồ**: **8 chữ số** (ví dụ: `12345678`).

---

## 3. DANH MỤC TOPIC MQTT CHI TIẾT

Tiền tố chung: `smartbox/{device_id}/` (ví dụ `smartbox/SB-001/`)

### A. Lệnh từ Server xuống ESP32 (`cmd/...`)

#### 1. Điều khiển màn hình giao diện (`cmd/ui`)
- **Topic:** `smartbox/{device_id}/cmd/ui` (QoS 1)
- **Mô tả:** Server ra lệnh cho ESP32 chuyển sang Scene tương ứng kèm các tham số hiển thị.
- **Các màn hình hỗ trợ:**

| Giá trị `screen` | Mục đích | Các trường tham số đi kèm |
| :--- | :--- | :--- |
| `"idle"` | Màn hình chờ (Screensaver) | Không |
| `"main_menu"` | Menu chính (Gửi / Nhận / Hỗ trợ) | Không |
| `"box_select"` | Màn hình chọn cỡ tủ (S / M) | Không |
| `"enter_phone"` | Bàn phím nhập SĐT người nhận | Không |
| `"enter_otp"` | Bàn phím nhập mã OTP 8 số | Không |
| `"payment"` | Màn hình hiển thị mã VietQR | `amount_vnd` (số nguyên), `qr_code` (chuỗi URL VietQR hoặc raw data QR) |
| `"door_guide"` | Hướng dẫn mở tủ & đóng cửa | `mode`: `"deposit"` hoặc `"pickup"`, `box`: `0..4`, `auto_open`: boolean tùy chọn; `true` khi server sẽ tự gửi lệnh mở sau thanh toán |
| `"result"` | Hiển thị OTP dạng số trước khi mở ngăn gửi; không hiển thị QR | `otp`: chuỗi 8 số, `box`: `0..3`, `order_code`: mã đơn |
| `"overdue"` | Báo quá hạn gửi hàng | `overdue_days`: số ngày trễ, `daily_rate`: đơn giá phạt/ngày, `box`: `0..3` |
| `"loading"` | Vòng xoay spinner chờ xử lý | `loading_mode`: `"create_order"`, `"verify_otp"`, hoặc `"check_box"` |
| `"message"` / `"alert"` | Thông báo / Cảnh báo lỗi | `title`: tiêu đề, `message`: nội dung thông báo |

*Ví dụ payload điều khiển sang màn hình Thanh toán VietQR:*
```json
{
  "screen": "payment",
  "order_code": "ORD-12345",
  "amount_vnd": 12000,
  "qr_code": "https://img.vietqr.io/image/970422-123456789-compact2.png?amount=12000&addInfo=SB12345"
}
```

*Ví dụ payload sang màn hình Báo quá hạn:*
```json
{
  "screen": "overdue",
  "box": 1,
  "overdue_days": 2,
  "daily_rate": 3000,
  "amount_vnd": 6000
}
```

---

#### 2. Lệnh mở chốt khóa ngăn tủ (`cmd/unlock`)
- **Topic:** `smartbox/{device_id}/cmd/unlock` (QoS 1)
- **Mô tả:** Server kích hoạt servo gạt chốt mở tủ.
- **Payload:**
```json
{
  "box": 2,
  "request_id": "req_9f8a7b6c"
}
```
*Lưu ý:* `box` từ `0` đến `3` là các ngăn cho thuê; `box = 4` là mở Cửa Kỹ Thuật (dành cho Admin).

---

#### 3. Lệnh khởi động lại ESP32 (`cmd/reboot`)
- **Topic:** `smartbox/{device_id}/cmd/reboot` (QoS 1)
- **Payload:** `{"request_id": "req_reboot_01"}`

#### 4. Yêu cầu gửi báo cáo tức thời (`cmd/request_status`)
- **Topic:** `smartbox/{device_id}/cmd/request_status` (QoS 0)
- **Payload:** `{}`

---

### B. Sự kiện từ ESP32 gửi lên Server (`evt/...`)

#### 1. Sự kiện nhập phím trên bàn phím (`evt/keypad`)
- **Topic:** `smartbox/{device_id}/evt/keypad` (QoS 1)
- **Mô tả:** Gửi chuỗi người dùng đã nhập sau khi bấm phím xác nhận `[A]`.
- **Trường hợp gửi OTP 8 số (Nhận đồ):**
```json
{
  "action": "pickup_otp",
  "value": "88889999",
  "timestamp": 1729245600
}
```
- **Trường hợp gửi SĐT 10 số kèm cỡ ngăn đã chọn (Gửi hàng):**
```json
{
  "action": "deposit_phone",
  "value": "0987654321",
  "extra": "S",
  "timestamp": 1729245600
}
```

---

#### 2. Sự kiện công tắc hành trình cửa thay đổi (`evt/door`)
- **Topic:** `smartbox/{device_id}/evt/door` (QoS 1)
- **Mô tả:** Bắn ngay lập tức khi trạng thái đóng/mở của bất kỳ ngăn nào thay đổi.
- **Payload:**
```json
{
  "box": 0,
  "door_closed": true,
  "timestamp": 1729245610
}
```
*(Nếu `door_closed = false`: Cửa đang mở; nếu `door_closed = true`: Cửa đã đóng chặt).*

---

#### 3. Sự kiện bấm phím [A] xác nhận kết thúc đơn (`evt/confirm_finish`)
- **Topic:** `smartbox/{device_id}/evt/confirm_finish` (QoS 1)
- **Mô tả:** Sau khi lấy/bỏ đồ và đóng chặt cửa tủ, người dùng **bấm phím `[A]`** để xác nhận kết thúc giao dịch. Server dùng event này để chính thức chuyển trạng thái đơn hàng sang `STORED` (nếu gửi) hoặc `COMPLETED` (nếu nhận).
- **Payload:**
```json
{
  "action": "pickup_confirmed",
  "box": 0,
  "timestamp": 1729245615
}
```
*(Hoặc `"action": "deposit_confirmed"`).*

---

#### 4. Kết quả thực thi servo (`evt/unlock_result`)
- **Topic:** `smartbox/{device_id}/evt/unlock_result` (QoS 1)
- **Payload:**
```json
{
  "box": 2,
  "request_id": "req_9f8a7b6c",
  "success": true,
  "error": null
}
```

---

### C. Báo cáo trạng thái định kỳ (`status/...`)

#### 1. Trạng thái toàn bộ các ngăn tủ (`status/boxes`)
- **Topic:** `smartbox/{device_id}/status/boxes` (QoS 0, Retain: true, định kỳ 30 giây hoặc khi có thay đổi)
- **Payload:**
```json
{
  "device_id": "SB-001",
  "timestamp": 1729245600,
  "boxes": [
    { "box": 0, "size": "S", "door_closed": true },
    { "box": 1, "size": "S", "door_closed": true },
    { "box": 2, "size": "M", "door_closed": true },
    { "box": 3, "size": "S", "door_closed": true },
    { "box": 4, "size": "TECH", "door_closed": true }
  ]
}
```

#### 2. Nhịp tim thiết bị (`status/heartbeat`)
- **Topic:** `smartbox/{device_id}/status/heartbeat` (QoS 0, Retain: true, định kỳ 60 giây)
- **Payload:**
```json
{
  "device_id": "SB-001",
  "uptime_s": 3600,
  "wifi_rssi": -58,
  "free_heap": 182450,
  "timestamp": 1729245600
}
```

#### 3. Trạng thái kết nối (`status/availability`)
- **Topic:** `smartbox/{device_id}/status/availability` (QoS 1, Retain: true)
- **Payload:** Chuỗi `"online"` khi kết nối, hoặc `"offline"` qua cơ chế MQTT Last Will and Testament (LWT).

---

## 4. QUY TRÌNH NGHIỆP VỤ (SEQUENCE DIAGRAMS)

### A. Luồng Khách Thuê Tủ Gửi Đồ (Deposit Flow)

```mermaid
sequenceDiagram
    autonumber
    actor User as Khách gửi hàng
    participant ESP as ESP32 SmartBox
    participant Server as FastAPI Server

    User->>ESP: Chọn cỡ tủ (S / M) trên màn hình
    User->>ESP: Nhập SĐT người nhận (10 số) -> Xem lại đơn -> Bấm [A]
    ESP->>Server: evt/keypad (action="deposit_phone", value="0987654321", extra="S")
    ESP->>ESP: Hiện SceneLoading ("Tạo đơn gửi hàng...")
    Server->>Server: Tìm ngăn trống cỡ S (ngăn 0, 1 hoặc 3)
    Server->>Server: Tạo đơn và OTP 8 số cho tài khoản người nhận
    Server->>ESP: cmd/ui (screen="result", otp="12345678", box=0)
    ESP->>User: Hiển thị OTP dạng số; không hiển thị QR
    User->>ESP: Bấm [A] mở ngăn gửi hàng
    ESP->>ESP: Gạt servo mở ngăn số 1
    ESP->>Server: evt/door (box=0, door_closed=false)
    User->>ESP: Cất kiện hàng & đóng chặt cửa tủ
    ESP->>Server: evt/door (box=0, door_closed=true)
    ESP->>User: Nhắc: ">> Nhấn [A] để hoàn tất <<"
    User->>ESP: Bấm phím [A]
    ESP->>Server: evt/confirm_finish (action="deposit_confirmed", box=0)
    ESP->>User: Phát nhạc Buzzer + Hiện màn hình "GỬI HÀNG THÀNH CÔNG!"
    Server->>Server: Cập nhật Order: STORED, Compartment: OCCUPIED
```

---

### B. Luồng Khách Nhận Đồ Đúng Hạn (Pickup On-time Flow)

```mermaid
sequenceDiagram
    autonumber
    actor User as Khách nhận đồ
    participant ESP as ESP32 SmartBox
    participant Server as FastAPI Server
    participant Pay as Cổng thanh toán

    User->>ESP: Chọn [2] Nhận hàng trên Menu
    ESP->>User: Hiện bàn phím nhập mã nhận đồ 8 số
    User->>ESP: Nhập 8 số OTP -> Bấm [A]
    ESP->>Server: evt/keypad (action="pickup_otp", value="12345678")
    ESP->>ESP: Hiện SceneLoading ("Xác thực mã nhận đồ...")
    Server->>Server: Kiểm tra OTP trong DB -> Hợp lệ & Đúng hạn (ngăn 0)
    Server->>Pay: Tạo QR cho toàn bộ phí lưu trữ
    Server->>ESP: cmd/ui (screen="payment", amount_vnd=5000, qr_code="...")
    User->>Pay: Quét QR và thanh toán
    Pay->>Server: Webhook xác nhận thanh toán
    Server->>ESP: cmd/ui (screen="door_guide", mode="pickup", box=0, auto_open=true)
    Server->>ESP: cmd/unlock (box=0)
    ESP->>ESP: Gạt servo mở ngăn số 1
    ESP->>Server: evt/door (box=0, door_closed=false)
    User->>ESP: Lấy hết đồ ra & đóng cửa tủ lại
    ESP->>Server: evt/door (box=0, door_closed=true)
    ESP->>User: Nhắc: ">> Nhấn [A] để hoàn tất <<"
    User->>ESP: Bấm phím [A]
    ESP->>Server: evt/confirm_finish (action="pickup_confirmed", box=0)
    ESP->>User: Phát nhạc Buzzer + Hiện màn hình "NHẬN ĐỒ THÀNH CÔNG!"
    Server->>Server: Cập nhật Order: COMPLETED, Compartment: AVAILABLE
```

---

### C. Luồng Khách Nhận Đồ Quá Hạn (Pickup Overdue Flow)

```mermaid
sequenceDiagram
    autonumber
    actor User as Khách nhận đồ
    participant ESP as ESP32 SmartBox
    participant Server as FastAPI Server
    participant Pay as Cổng VietQR

    User->>ESP: Nhập 8 số OTP -> Bấm [A]
    ESP->>Server: evt/keypad (action="pickup_otp", value="77777777")
    Server->>Server: Tính phí: ngày đầu 5.000đ + phát sinh 6.000đ = 11.000đ
    Server->>Pay: Tạo mã VietQR thu toàn bộ 11.000đ
    Server->>ESP: cmd/ui (screen="payment", amount_vnd=11000, qr_code="...")
    ESP->>User: Hiện mã VietQR thanh toán 11.000đ
    User->>Pay: Chuyển khoản thành công
    Pay->>Server: Webhook xác nhận PAID
    Server->>ESP: cmd/ui (screen="door_guide", mode="pickup", box=1, auto_open=true)
    Server->>ESP: cmd/unlock (box=1)
    ESP->>User: Mở tủ -> Khách lấy đồ -> Đóng cửa -> Bấm [A] hoàn tất
```
