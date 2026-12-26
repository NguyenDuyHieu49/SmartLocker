# SmartBox API Specification

> Tài liệu tổng hợp giao thức MQTT và HTTP REST cho hệ thống tủ gửi đồ thông minh SmartBox.
>
> **Kiến trúc**: Server → ESP (ESP chỉ thực thi lệnh từ server và báo cáo trạng thái, không tự quyết).
> **Cơ chế khóa**: Ngàm cơ học — chỉ cần `unlock` (mở chốt), cửa đóng thì tự khóa. Không có lệnh `lock` từ xa.

---

## Quy ước chung

### MQTT

| Thuộc tính | Giá trị |
|---|---|
| **Topic prefix** | `smartbox/{device_id}/` |
| **device_id** | ID duy nhất của tủ (MAC address hoặc serial) |
| **Payload format** | JSON (UTF-8) |
| **QoS — lệnh điều khiển** | QoS 1 (đảm bảo gửi ít nhất 1 lần) |
| **QoS — heartbeat/status** | QoS 0 (fire-and-forget) |
| **Retained** | `ON` cho các topic status (subscriber mới nhận ngay trạng thái hiện tại) |

### Hướng giao tiếp

| Ký hiệu | Nghĩa |
|---|---|
| **Server → ESP** (SUB) | ESP subscribe topic này, server publish lệnh xuống |
| **ESP → Server** (PUB) | ESP publish lên topic này, server subscribe để nhận |

### HTTP REST (trên ESP)

- Chạy trực tiếp trên ESP32, phục vụ kỹ thuật viên kết nối cùng mạng local.
- Không có authentication (chỉ dùng local network).
- Response format: JSON.

---

# 🚀 Phần 1: MVP (Minimum Viable Product)

> **Mục tiêu MVP**: Admin điều khiển tủ từ xa qua MQTT — xem trạng thái, mở ngăn, đánh dấu trống/đầy. ESP báo cáo sự kiện cửa và heartbeat. Kỹ thuật viên cấu hình WiFi/servo qua web local.

---

## 1.1 MQTT — MVP

### 1.1.1 Server → ESP (ESP Subscribe)

#### `smartbox/{device_id}/cmd/unlock`

Lệnh mở chốt ngăn tủ từ xa.

| Thuộc tính | Giá trị |
|---|---|
| **Direction** | Server → ESP |
| **QoS** | 1 |
| **Retain** | No |

**Payload:**

```json
{
  "box": 2,
  "request_id": "req_abc123"
}
```

| Field | Type | Mô tả |
|---|---|---|
| `box` | `uint8` | Chỉ số ngăn (0–4) |
| `request_id` | `string` | ID yêu cầu để server đối chiếu response |

**ESP phản hồi** → publish lên `smartbox/{device_id}/evt/unlock_result`:

```json
{
  "box": 2,
  "request_id": "req_abc123",
  "success": true,
  "error": null
}
```

| Field | Type | Mô tả |
|---|---|---|
| `success` | `bool` | `true` = servo đã mở chốt thành công |
| `error` | `string|null` | Mã lỗi nếu thất bại: `"servo_fault"`, `"invalid_box"` |

---

#### `smartbox/{device_id}/cmd/set_box`

Đánh dấu ngăn là đầy (đã gửi đồ) hoặc trống (đã lấy đồ). Server toàn quyền quản lý trạng thái này.

| Thuộc tính | Giá trị |
|---|---|
| **Direction** | Server → ESP |
| **QoS** | 1 |
| **Retain** | No |

**Payload:**

```json
{
  "box": 0,
  "occupied": true,
  "request_id": "req_xyz456"
}
```

| Field | Type | Mô tả |
|---|---|---|
| `box` | `uint8` | Chỉ số ngăn (0–4) |
| `occupied` | `bool` | `true` = đầy, `false` = trống |
| `request_id` | `string` | ID yêu cầu |

**ESP phản hồi** → publish lên `smartbox/{device_id}/evt/set_box_result`:

```json
{
  "box": 0,
  "request_id": "req_xyz456",
  "success": true
}
```

---

#### `smartbox/{device_id}/cmd/reboot`

Khởi động lại ESP từ xa.

| Thuộc tính | Giá trị |
|---|---|
| **Direction** | Server → ESP |
| **QoS** | 1 |
| **Retain** | No |

**Payload:**

```json
{
  "request_id": "req_reboot01"
}
```

**ESP phản hồi** → publish lên `smartbox/{device_id}/evt/reboot_ack` rồi restart:

```json
{
  "request_id": "req_reboot01",
  "reboot_in_ms": 1000
}
```

---

#### `smartbox/{device_id}/cmd/request_status`

Server yêu cầu ESP gửi lại toàn bộ trạng thái hiện tại (force refresh).

| Thuộc tính | Giá trị |
|---|---|
| **Direction** | Server → ESP |
| **QoS** | 0 |
| **Retain** | No |

**Payload:**

```json
{}
```

**ESP phản hồi** → publish lên `smartbox/{device_id}/status/boxes` (xem mục 1.1.2).

---

### 1.1.2 ESP → Server (ESP Publish)

#### `smartbox/{device_id}/status/boxes`

Trạng thái tổng quan tất cả 5 ngăn. Publish khi khởi động, khi có thay đổi, hoặc khi nhận `cmd/request_status`.

| Thuộc tính | Giá trị |
|---|---|
| **Direction** | ESP → Server |
| **QoS** | 0 |
| **Retain** | Yes |

**Payload:**

```json
{
  "device_id": "SB-001",
  "timestamp": 1729148400,
  "boxes": [
    { "box": 0, "occupied": false, "door_closed": true },
    { "box": 1, "occupied": true,  "door_closed": true },
    { "box": 2, "occupied": true,  "door_closed": false },
    { "box": 3, "occupied": false, "door_closed": true },
    { "box": 4, "occupied": false, "door_closed": true }
  ]
}
```

| Field | Type | Mô tả |
|---|---|---|
| `device_id` | `string` | ID thiết bị |
| `timestamp` | `uint32` | Unix timestamp (từ RTC) |
| `boxes[].box` | `uint8` | Chỉ số ngăn (0–4) |
| `boxes[].occupied` | `bool` | `true` = đang chứa đồ |
| `boxes[].door_closed` | `bool` | `true` = cửa đóng (limit switch) |

---

#### `smartbox/{device_id}/evt/door`

Sự kiện cửa đóng/mở — ESP publish ngay khi limit switch thay đổi trạng thái.

| Thuộc tính | Giá trị |
|---|---|
| **Direction** | ESP → Server |
| **QoS** | 1 |
| **Retain** | No |

**Payload:**

```json
{
  "box": 2,
  "door_closed": true,
  "timestamp": 1729148500
}
```

| Field | Type | Mô tả |
|---|---|---|
| `box` | `uint8` | Chỉ số ngăn |
| `door_closed` | `bool` | `true` = vừa đóng, `false` = vừa mở |
| `timestamp` | `uint32` | Thời điểm sự kiện |

---

#### `smartbox/{device_id}/status/heartbeat`

Heartbeat định kỳ — ESP publish mỗi `STATUS_REPORT_INTERVAL_MS` (hiện tại 5s, nên tăng lên 30–60s cho production).

| Thuộc tính | Giá trị |
|---|---|
| **Direction** | ESP → Server |
| **QoS** | 0 |
| **Retain** | Yes |

**Payload:**

```json
{
  "device_id": "SB-001",
  "uptime_s": 3600,
  "wifi_rssi": -45,
  "free_heap": 120000,
  "timestamp": 1729148400
}
```

| Field | Type | Mô tả |
|---|---|---|
| `uptime_s` | `uint32` | Thời gian hoạt động (giây) |
| `wifi_rssi` | `int8` | Cường độ tín hiệu WiFi (dBm) |
| `free_heap` | `uint32` | RAM trống (bytes) |
| `timestamp` | `uint32` | Unix timestamp |

---

### Tổng kết MQTT MVP

| # | Topic | Hướng | QoS | Retain | Mục đích |
|---|---|---|---|---|---|
| 1 | `cmd/unlock` | Server→ESP | 1 | No | Mở chốt ngăn |
| 2 | `cmd/set_box` | Server→ESP | 1 | No | Đánh dấu đầy/trống |
| 3 | `cmd/reboot` | Server→ESP | 1 | No | Khởi động lại ESP |
| 4 | `cmd/request_status` | Server→ESP | 0 | No | Yêu cầu gửi lại trạng thái |
| 5 | `status/boxes` | ESP→Server | 0 | Yes | Trạng thái 5 ngăn |
| 6 | `evt/door` | ESP→Server | 1 | No | Sự kiện cửa đóng/mở |
| 7 | `status/heartbeat` | ESP→Server | 0 | Yes | Heartbeat + hệ thống |
| 8 | `evt/unlock_result` | ESP→Server | 1 | No | Phản hồi lệnh unlock |
| 9 | `evt/set_box_result` | ESP→Server | 1 | No | Phản hồi lệnh set_box |
| 10 | `evt/reboot_ack` | ESP→Server | 1 | No | Xác nhận trước khi reboot |

> **Tổng: 4 topic SUB (ESP lắng nghe) + 6 topic PUB (ESP gửi đi)**

---

## 1.2 HTTP REST — MVP

> Web server chạy trên ESP32, chỉ dùng qua mạng local bởi kỹ thuật viên.

### `GET /`

Trang cấu hình chính — giao diện HTML đơn giản để kỹ thuật viên cấu hình WiFi và xem trạng thái.

**Response:** HTML page

---

### `GET /api/status`

Xem trạng thái nhanh của thiết bị.

**Response:**

```json
{
  "device_id": "SB-001",
  "firmware": "1.0.0",
  "uptime_s": 7200,
  "wifi": {
    "ssid": "SmartBox-Net",
    "rssi": -42,
    "ip": "192.168.1.100"
  },
  "mqtt_connected": true,
  "boxes": [
    { "box": 0, "occupied": false, "door_closed": true },
    { "box": 1, "occupied": true,  "door_closed": true },
    { "box": 2, "occupied": false, "door_closed": true },
    { "box": 3, "occupied": false, "door_closed": true },
    { "box": 4, "occupied": false, "door_closed": true }
  ]
}
```

---

### `POST /api/wifi`

Lưu cấu hình WiFi mới. ESP sẽ kết nối lại sau khi lưu.

**Request Body:**

```json
{
  "ssid": "MyWiFi",
  "password": "12345678"
}
```

**Response:**

```json
{
  "success": true,
  "message": "WiFi config saved. Reconnecting..."
}
```

---

### `POST /api/servo/calib`

Căn chỉnh góc servo cho từng ngăn.

**Request Body:**

```json
{
  "box": 0,
  "lock_angle": 0,
  "unlock_angle": 95
}
```

**Response:**

```json
{
  "success": true,
  "box": 0,
  "lock_angle": 0,
  "unlock_angle": 95
}
```

---

### `POST /api/reboot`

Khởi động lại ESP.

**Request Body:** (không cần)

**Response:**

```json
{
  "success": true,
  "message": "Rebooting in 1s..."
}
```

---

### Tổng kết HTTP MVP

| # | Method | Endpoint | Mục đích |
|---|---|---|---|
| 1 | GET | `/` | Trang cấu hình HTML |
| 2 | GET | `/api/status` | Trạng thái thiết bị |
| 3 | POST | `/api/wifi` | Lưu cấu hình WiFi |
| 4 | POST | `/api/servo/calib` | Căn chỉnh góc servo |
| 5 | POST | `/api/reboot` | Khởi động lại ESP |

---

# 🏗️ Phần 2: Hoàn thiện (Full Version)

> **Bao gồm tất cả MVP + các tính năng bổ sung bên dưới.**

---

## 2.1 MQTT — Bổ sung so với MVP

### 2.1.1 Server → ESP (Bổ sung)

#### `smartbox/{device_id}/cmd/ota`

Server chỉ định URL firmware, ESP tự tải và nạp OTA.

| Thuộc tính | Giá trị |
|---|---|
| **Direction** | Server → ESP |
| **QoS** | 1 |
| **Retain** | No |

**Payload:**

```json
{
  "url": "https://cdn.example.com/firmware/smartbox_v1.2.0.bin",
  "version": "1.2.0",
  "md5": "a1b2c3d4e5f6...",
  "request_id": "req_ota01"
}
```

| Field | Type | Mô tả |
|---|---|---|
| `url` | `string` | URL tải firmware |
| `version` | `string` | Phiên bản firmware mới |
| `md5` | `string` | Checksum MD5 để xác minh |
| `request_id` | `string` | ID yêu cầu |

**ESP phản hồi** → publish lên `smartbox/{device_id}/evt/ota_progress`:

```json
{
  "request_id": "req_ota01",
  "state": "downloading",
  "progress": 45,
  "error": null
}
```

| `state` | Mô tả |
|---|---|
| `"downloading"` | Đang tải firmware |
| `"installing"` | Đang ghi vào flash |
| `"success"` | Hoàn tất, sắp reboot |
| `"failed"` | Lỗi (xem field `error`) |

---

#### `smartbox/{device_id}/cmd/config`

Server gửi cấu hình từ xa — timeout, khoảng heartbeat, v.v.

| Thuộc tính | Giá trị |
|---|---|
| **Direction** | Server → ESP |
| **QoS** | 1 |
| **Retain** | Yes |

**Payload:**

```json
{
  "door_timeout_ms": 15000,
  "heartbeat_interval_s": 30,
  "status_report_interval_s": 60,
  "request_id": "req_cfg01"
}
```

| Field | Type | Mô tả |
|---|---|---|
| `door_timeout_ms` | `uint32` | Thời gian chờ đóng cửa trước khi cảnh báo (ms) |
| `heartbeat_interval_s` | `uint16` | Khoảng cách giữa các heartbeat (giây) |
| `status_report_interval_s` | `uint16` | Khoảng cách báo cáo trạng thái đầy đủ (giây) |
| `request_id` | `string` | ID yêu cầu |

**ESP phản hồi** → publish lên `smartbox/{device_id}/evt/config_ack`:

```json
{
  "request_id": "req_cfg01",
  "success": true,
  "applied": {
    "door_timeout_ms": 15000,
    "heartbeat_interval_s": 30,
    "status_report_interval_s": 60
  }
}
```

---

### 2.1.2 ESP → Server (Bổ sung)

#### `smartbox/{device_id}/evt/audit`

Audit log — ESP gửi mọi sự kiện quan trọng lên server để lưu lịch sử.

| Thuộc tính | Giá trị |
|---|---|
| **Direction** | ESP → Server |
| **QoS** | 1 |
| **Retain** | No |

**Payload:**

```json
{
  "event": "unlock_executed",
  "box": 2,
  "source": "mqtt_cmd",
  "request_id": "req_abc123",
  "timestamp": 1729148500,
  "detail": null
}
```

| `event` | Mô tả |
|---|---|
| `"unlock_executed"` | Đã mở chốt ngăn |
| `"door_opened"` | Cửa được mở (limit switch) |
| `"door_closed"` | Cửa được đóng |
| `"box_set_occupied"` | Ngăn được đánh dấu đầy |
| `"box_set_empty"` | Ngăn được đánh dấu trống |
| `"reboot"` | ESP khởi động lại |
| `"boot"` | ESP vừa khởi động |
| `"mqtt_connected"` | Kết nối MQTT thành công |
| `"mqtt_disconnected"` | Mất kết nối MQTT |
| `"wifi_connected"` | Kết nối WiFi thành công |
| `"wifi_disconnected"` | Mất kết nối WiFi |
| `"ota_start"` | Bắt đầu cập nhật OTA |
| `"ota_success"` | OTA thành công |
| `"ota_failed"` | OTA thất bại |
| `"config_updated"` | Cấu hình đã được cập nhật |
| `"servo_fault"` | Lỗi servo (không phản hồi) |

| Field | Type | Mô tả |
|---|---|---|
| `event` | `string` | Loại sự kiện (xem bảng trên) |
| `box` | `uint8|null` | Ngăn liên quan (null nếu sự kiện hệ thống) |
| `source` | `string` | Nguồn kích hoạt: `"mqtt_cmd"`, `"local"`, `"system"` |
| `request_id` | `string|null` | ID yêu cầu gốc (null nếu không phải từ lệnh) |
| `timestamp` | `uint32` | Unix timestamp |
| `detail` | `string|null` | Thông tin bổ sung |

---

#### `smartbox/{device_id}/evt/alert`

Cảnh báo bất thường — ESP gửi khi phát hiện tình huống cần chú ý.

| Thuộc tính | Giá trị |
|---|---|
| **Direction** | ESP → Server |
| **QoS** | 1 |
| **Retain** | No |

**Payload:**

```json
{
  "alert": "door_open_timeout",
  "box": 3,
  "severity": "warning",
  "message": "Box 3 door open > 15000ms",
  "timestamp": 1729148600
}
```

| `alert` | Mô tả |
|---|---|
| `"door_open_timeout"` | Cửa mở quá lâu (vượt `door_timeout_ms`) |
| `"servo_fault"` | Servo không phản hồi hoặc lỗi I2C |
| `"switch_fault"` | Limit switch trả giá trị bất thường |
| `"low_memory"` | Free heap dưới ngưỡng an toàn |
| `"rtc_fault"` | Module RTC không phản hồi |

| Field | Type | Mô tả |
|---|---|---|
| `alert` | `string` | Loại cảnh báo |
| `box` | `uint8|null` | Ngăn liên quan |
| `severity` | `string` | `"warning"` hoặc `"critical"` |
| `message` | `string` | Mô tả ngắn bằng tiếng Anh |
| `timestamp` | `uint32` | Unix timestamp |

---

#### `smartbox/{device_id}/evt/ota_progress`

Tiến trình cập nhật OTA (xem payload ở mục `cmd/ota` phía trên).

---

#### `smartbox/{device_id}/evt/config_ack`

Xác nhận cấu hình đã áp dụng (xem payload ở mục `cmd/config` phía trên).

---

### Tổng kết MQTT Hoàn thiện (MVP + Bổ sung)

| # | Topic | Hướng | QoS | Retain | Phase | Mục đích |
|---|---|---|---|---|---|---|
| 1 | `cmd/unlock` | Server→ESP | 1 | No | MVP | Mở chốt ngăn |
| 2 | `cmd/set_box` | Server→ESP | 1 | No | MVP | Đánh dấu đầy/trống |
| 3 | `cmd/reboot` | Server→ESP | 1 | No | MVP | Khởi động lại |
| 4 | `cmd/request_status` | Server→ESP | 0 | No | MVP | Force refresh trạng thái |
| 5 | `cmd/ota` | Server→ESP | 1 | No | Full | Cập nhật firmware OTA |
| 6 | `cmd/config` | Server→ESP | 1 | Yes | Full | Cấu hình từ xa |
| 7 | `status/boxes` | ESP→Server | 0 | Yes | MVP | Trạng thái 5 ngăn |
| 8 | `status/heartbeat` | ESP→Server | 0 | Yes | MVP | Heartbeat + hệ thống |
| 9 | `evt/door` | ESP→Server | 1 | No | MVP | Sự kiện cửa đóng/mở |
| 10 | `evt/unlock_result` | ESP→Server | 1 | No | MVP | Phản hồi unlock |
| 11 | `evt/set_box_result` | ESP→Server | 1 | No | MVP | Phản hồi set_box |
| 12 | `evt/reboot_ack` | ESP→Server | 1 | No | MVP | Xác nhận reboot |
| 13 | `evt/audit` | ESP→Server | 1 | No | Full | Log mọi sự kiện |
| 14 | `evt/alert` | ESP→Server | 1 | No | Full | Cảnh báo bất thường |
| 15 | `evt/ota_progress` | ESP→Server | 1 | No | Full | Tiến trình OTA |
| 16 | `evt/config_ack` | ESP→Server | 1 | No | Full | Xác nhận config |

> **Tổng: 6 topic SUB + 10 topic PUB = 16 topics**
> **MVP: 4 SUB + 6 PUB = 10 topics**

---

## 2.2 HTTP REST — Hoàn thiện

> Giữ nguyên 5 endpoint MVP. Không cần thêm HTTP endpoint cho full version vì các tính năng mới đều đi qua MQTT.

| # | Method | Endpoint | Phase | Mục đích |
|---|---|---|---|---|
| 1 | GET | `/` | MVP | Trang cấu hình HTML |
| 2 | GET | `/api/status` | MVP | Trạng thái thiết bị |
| 3 | POST | `/api/wifi` | MVP | Lưu cấu hình WiFi |
| 4 | POST | `/api/servo/calib` | MVP | Căn chỉnh góc servo |
| 5 | POST | `/api/reboot` | MVP | Khởi động lại ESP |

---

## Sơ đồ luồng dữ liệu

```
┌──────────────┐          MQTT Broker           ┌──────────────┐
│              │  cmd/unlock ──────────────────► │              │
│              │  cmd/set_box ─────────────────► │              │
│    SERVER    │  cmd/reboot ──────────────────► │    ESP32     │
│   (Admin)    │  cmd/request_status ──────────► │   SmartBox   │
│              │  cmd/ota ─────────────────────► │              │
│              │  cmd/config ──────────────────► │              │
│              │                                 │              │
│              │ ◄──────────── status/boxes      │              │
│              │ ◄──────────── status/heartbeat  │              │
│              │ ◄──────────── evt/door          │              │
│              │ ◄──────────── evt/unlock_result │              │
│              │ ◄──────────── evt/audit         │              │
│              │ ◄──────────── evt/alert         │              │
└──────────────┘                                 └──────┬───────┘
                                                        │
                              HTTP (local)              │
                    ┌───────────────────────────────────┘
                    │
              ┌─────▼─────┐
              │ Kỹ thuật  │  GET /api/status
              │   viên    │  POST /api/wifi
              │ (mobile)  │  POST /api/servo/calib
              └───────────┘
```

---

## Phụ lục: ESP Subscribe/Publish Summary

### ESP phải Subscribe (lắng nghe):

```
smartbox/{device_id}/cmd/unlock
smartbox/{device_id}/cmd/set_box
smartbox/{device_id}/cmd/reboot
smartbox/{device_id}/cmd/request_status
smartbox/{device_id}/cmd/ota          ← Full only
smartbox/{device_id}/cmd/config       ← Full only
```

### ESP phải Publish (gửi đi):

```
smartbox/{device_id}/status/boxes       (retain)
smartbox/{device_id}/status/heartbeat   (retain)
smartbox/{device_id}/evt/door
smartbox/{device_id}/evt/unlock_result
smartbox/{device_id}/evt/set_box_result
smartbox/{device_id}/evt/reboot_ack
smartbox/{device_id}/evt/audit          ← Full only
smartbox/{device_id}/evt/alert          ← Full only
smartbox/{device_id}/evt/ota_progress   ← Full only
smartbox/{device_id}/evt/config_ack     ← Full only
```
