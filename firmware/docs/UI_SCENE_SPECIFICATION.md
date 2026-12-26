# SmartBox - Đặc Tả Thiết Kế Giao Diện Màn Hình (UI Scene Specification)

> **Tài liệu thiết kế giao diện hiển thị cho tủ gửi đồ thông minh SmartBox.**  
> Dựa trên kết quả phỏng vấn kỹ thuật `/grill-me` và logic nghiệp vụ hệ thống.

---

## 1. Thông Số Phần Cứng & Phong Cách Thiết Kế

| Thông số | Giá trị | Ghi chú |
|---|---|---|
| **Kích thước màn hình** | 1.54 inch | Màn vuông nhỏ gọn |
| **Độ phân giải** | 240 x 240 pixels | Tỷ lệ 1:1 (ST7789 SPI) |
| **Cảm ứng** | **Không cảm ứng (Non-Touch)** | Toàn bộ thao tác qua phím cứng |
| **Bàn phím điều khiển** | Ma trận phím 4x4 | `0–9`, `*`, `#`, `A`, `B`, `C`, `D` |
| **Phong cách đồ họa** | **Tối giản đơn sắc (Monochrome)** | Đen (#000000) & Trắng (#FFFFFF) |
| **Lý do chọn Monochrome** | **Độ tương phản cao nhất ngoài trời** | Dễ đọc dưới ánh nắng, nét chữ rõ ràng, tiết kiệm tài nguyên vi điều khiển |
| **Độ dày viền & Icon** | 2px viền nét cứng (Border) | Nền đen chữ trắng; khi focus hoặc nút bấm thì đảo màu (Invert: Nền trắng chữ đen) |

---

## 2. Quy Ước Điều Hướng Bàn Phím Ma Trận 4x4

Do màn hình 1.54" không có cảm ứng, mọi tương tác của người dùng và kỹ thuật viên đều được chuẩn hóa qua 16 phím bấm:

```
┌───┬───┬───┬───┐
│ 1 │ 2 │ 3 │ A │  --> [A] : GỬI HÀNG
├───┼───┼───┼───┤
│ 4 │ 5 │ 6 │ B │  --> [B] : NHẬN HÀNG
├───┼───┼───┼───┤
│ 7 │ 8 │ 9 │ C │  --> [C] : HỖ TRỢ / HỦY GIAO DỊCH
├───┼───┼───┼───┤
│ * │ 0 │ # │ D │  --> [D] : MENU KỸ THUẬT / CÀI ĐẶT
└───┴───┴───┴───┘
  │       │
  │       └─> [#] : XÁC NHẬN (ENTER / ĐỒNG Ý)
  └─────────> [*] : XÓA LÙI (BACKSPACE) / QUAY LẠI (BACK)
```

| Phím | Chức năng chính | Ngữ cảnh sử dụng |
|---|---|---|
| **A** | **Gửi hàng** (Drop-off) | Nhấn tại màn hình chờ để bắt đầu gửi đồ |
| **B** | **Nhận hàng** (Pick-up) | Nhấn tại màn hình chờ để nhập mã lấy đồ |
| **C** | **Hỗ trợ / Hủy** (Cancel/Support) | Bấm để hủy bỏ thao tác đang dở dang hoặc xem hotline trợ giúp |
| **D** | **Kỹ thuật viên** (Admin) | Dành cho bảo trì, nhập mã admin để test servo/công tắc |
| **0 – 9** | **Nhập số liệu** | Nhập mã OTP 8 số, chọn ngăn tủ, nhập số điện thoại |
| `*` | **Xóa / Quay lại** | Xóa 1 ký tự vừa nhập (Backspace) hoặc quay về màn hình trước |
| `#` | **Xác nhận / Tiếp tục** | Hoàn tất nhập liệu, gửi yêu cầu lên server, tiếp tục bước sau |

---

## 3. Kiến Trúc Vận Hành Nghiệp Vụ

### 3.1 Giai Đoạn MVP (Thuê Trực Tiếp Tại Tủ)

```
                       ┌─────────────────────────┐
                       │  NGƯỜI DÙNG TẠI TỦ      │
                       └────────────┬────────────┘
                                    │
               ┌────────────────────┴────────────────────┐
               ▼                                         ▼
         [A] GỬI HÀNG                              [B] NHẬN HÀNG
               │                                         │
       Kiểm tra mạng?                            Kiểm tra mạng?
       ┌───────┴───────┐                         ┌───────┴───────┐
       ▼               ▼                         ▼               ▼
   [CÓ MẠNG]      [MẤT MẠNG]                 [CÓ MẠNG]      [MẤT MẠNG]
       │               │                         │               │
Server tìm ngăn    CHẶN HOÀN TOÀN            Gửi OTP lên     CHẶN HOÀN TOÀN
    trống        Báo lỗi màn hình:             Server        Báo lỗi màn hình:
       │         "Mất kết nối server,            │           "Mất kết nối server,
Sinh OTP 8 số     tạm ngưng phục vụ"         Server OK        không thể lấy đồ"
       │                                         │
Hiển thị màn hình                             Mở tủ lấy đồ
  (Shipper chụp)                                 │
       │                                      Đóng tủ
Xác nhận [#]                                     │
       │                                     Server cập
Mở cửa bỏ đồ                                 nhật TRỐNG
       │
Đóng tủ -> Server
  gán CÓ HÀNG
```

#### Chi tiết quy tắc nghiệp vụ:
1. **Nguyên tắc cốt lõi giai đoạn MVP**:
   - **Server là nguồn chân lý duy nhất (Single Source of Truth)**. ESP chỉ là thiết bị đầu cuối thực thi lệnh và báo cáo cảm biến, không tự quyết.
   - **Khi MẤT MẠNG**: **TUYỆT ĐỐI KHÔNG CHO PHÉP THAO TÁC** (cả Gửi hàng lẫn Nhận hàng). Tủ chuyển sang trạng thái tạm ngưng phục vụ để tránh 100% rủi ro sai lệch dữ liệu, tranh chấp đơn hàng hoặc thất thoát tài sản.
   - **Vai trò của bộ nhớ Flash (NVS) ở MVP**: Chỉ dùng để lưu cấu hình phần cứng (WiFi, góc servo) và **bảo vệ dữ liệu khi cúp điện đột ngột** (đảm bảo khi có điện lại tủ biết ngăn nào đang có hàng, không tự bung chốt). Tuyệt đối **không dùng để xác thực mở tủ offline**.
2. **Gửi hàng (Drop-off)**:
   - *Có mạng*: Bấm `[A]` -> Chọn cỡ ngăn -> Nhập số điện thoại người nhận -> Xem lại đơn -> Server tạo đơn và cấp ngăn -> ESP chỉ hiển thị OTP dạng số để shipper lưu/chuyển cho người nhận -> Bấm `[A]` mở ngăn -> Bỏ đồ -> Đóng cửa -> Server cập nhật ngăn thành "Có hàng". Shipper không phải thanh toán.
   - *Mất mạng*: Bấm `[A]` -> ESP chuyển ngay sang `SceneAlert`: *"Mất kết nối máy chủ! Tạm thời không thể gửi hàng mới."*
3. **Nhận hàng (Pick-up)**:
   - *Có mạng*: Người nhận thanh toán **toàn bộ phí lưu trữ** trên web hoặc bấm `[B]`, nhập OTP 8 số để nhận mã QR tại tủ -> Cổng thanh toán gọi webhook hợp lệ -> Server đánh dấu `PAID`, gửi `door_guide` với `auto_open=true` và lệnh `cmd/unlock` -> Khách lấy đồ -> Đóng cửa -> ESP gửi sự kiện công tắc -> Server cập nhật đơn hoàn tất và ngăn thành "Trống".
   - *Mất mạng*: Bấm `[B]` -> ESP chuyển ngay sang `SceneAlert`: *"Mất kết nối máy chủ! Không thể xác thực mã lấy đồ. Vui lòng thử lại sau."*

---

### 3.2 Giai Đoạn Hoàn Thiện (App Di Động + Thanh Toán + TOTP)

- Tích hợp thuật toán **TOTP (Time-based One-Time Password)** đồng bộ giữa App di động và Module RTC DS3231 của SmartBox.
- Đơn hàng đã được thanh toán và đăng ký vị trí ngăn trên App trước.
- Khi shipper/khách đến tủ: Chỉ cần nhập mã TOTP từ app, tủ kiểm tra tính hợp lệ của mã theo thời gian thực (RTC) và mở ngăn ngay.
- **Ưu điểm vượt trội**: Quy trình gửi và nhận hoạt động hoàn toàn độc lập, nhất quán 100% cả khi Có mạng lẫn Mất mạng mà không sợ xung đột.

---

## 4. Chi Tiết Giao Diện Từng Màn Hình (240 x 240 Monochrome)

Mỗi màn hình được thiết kế theo bố cục khung chuẩn 3 phần:
- **Header (Top Bar: 26px)**: Icon trạng thái mạng (`ONLINE` / `OFFLINE`), Giờ RTC, Số ngăn trống.
- **Body (Vùng nội dung: 182px)**: Nội dung chính của màn hình, căn giữa, tương phản cao.
- **Footer (Bottom Bar: 32px)**: Hướng dẫn phím bấm chức năng tương ứng.

---

### Scene 1: Màn Hình Chờ (SceneIdle)

Màn hình mặc định khi không có ai thao tác.

```
┌──────────────────────────────┐  (240x240)
│ 14:35   [ONLINE]    Trống:3  │  <- Top Bar (26px)
├──────────────────────────────┤
│                              │
│         SMARTBOX             │
│      TỦ GỬI ĐỒ 24/7          │
│                              │
│    ┌────────────────────┐    │
│    │  [A] GỬI HÀNG      │    │  <- Nút bấm viền trắng
│    └────────────────────┘    │
│    ┌────────────────────┐    │
│    │  [B] NHẬN HÀNG     │    │
│    └────────────────────┘    │
│                              │
├──────────────────────────────┤
│ [C] Hỗ trợ      [D] Kỹ thuật │  <- Bottom Bar (32px)
└──────────────────────────────┘
```

- **Thành phần**:
  - Giờ hiện tại (từ DS3231), trạng thái mạng WiFi/MQTT, số lượng ngăn hiện đang trống.
  - 2 khối điều hướng to, rõ ràng: `[A] GỬI HÀNG` và `[B] NHẬN HÀNG`.
  - Nhấn `A` -> Chuyển sang luồng Gửi.
  - Nhấn `B` -> Chuyển sang luồng Nhận.
  - Nhấn `C` -> Hiện hotline hỗ trợ.
  - Nhấn `D` -> Màn hình đăng nhập kỹ thuật viên.

---

### Scene 2: Chọn Cấu Hình / Ngăn Gửi (SceneBoxSelect)

Xuất hiện sau khi nhấn `[A] Gửi hàng`.

```
┌──────────────────────────────┐
│ GỬI HÀNG            Trống:3  │
├──────────────────────────────┤
│ CHỌN KÍCH CỠ NGĂN:           │
│                              │
│  [1] Ngăn Nhỏ  (S)  - Sẵn 2  │
│  [2] Ngăn Vừa  (M)  - Sẵn 1  │
│  [3] Ngăn Lớn  (L)  - HẾT    │
│                              │
│ Bấm số [1] hoặc [2] để chọn  │
│                              │
├──────────────────────────────┤
│ [*] Quay lại        [#] Tiếp │
└──────────────────────────────┘
```

- **Thành phần**:
  - Danh sách kích cỡ ngăn còn trống.
  - Bấm phím số tương ứng (`1`, `2`, `3`) để chọn loại ngăn.
  - Ngăn nào hết chỗ sẽ hiển thị chữ `HẾT`.
  - Nhấn `*` để hủy và quay về màn hình chờ.

---

### Scene 3: Đang Xử Lý / Kết Nối Server (SceneLoading)

Xuất hiện khi chờ Server cấp ngăn hoặc kiểm tra mã OTP.

```
┌──────────────────────────────┐
│ VUI LÒNG CHỜ...              │
├──────────────────────────────┤
│                              │
│           [ o o o ]          │  <- Animation 3 chấm xoay vòng
│                              │
│      Đang kết nối Server     │
│      và khởi tạo ngăn tủ     │
│                              │
│        Xin đợi giây lát      │
│                              │
├──────────────────────────────┤
│ [*] Hủy yêu cầu              │
└──────────────────────────────┘
```

- **Thành phần**:
  - Hiển thị thông báo trạng thái đang giao tiếp mạng.
  - Cho phép bấm `*` nếu quá thời gian chờ (timeout 10s) để hủy thao tác.

---

### Scene 4: Hiển Thị Mã OTP Đơn Hàng (SceneResult)

Sau khi server cấp ngăn, màn hình chỉ hiển thị OTP dạng số. Shipper lưu hoặc chuyển mã này cho người nhận rồi bấm `[A]` để sang hướng dẫn mở ngăn gửi hàng. OTP vẫn đồng thời xuất hiện trong tài khoản người nhận. QR chỉ được dùng ở bước thanh toán của người nhận.

```
┌──────────────────────────────┐
│ CẤP NGĂN: SỐ 2               │
├──────────────────────────────┤
│  MÃ LẤY ĐỒ (OTP 8 SỐ):       │
│                              │
│   ┌──────────────────────┐   │
│   │   8492  1053         │   │  <- Font chữ lớn (32px), in đậm
│   └──────────────────────┘   │
│                              │
│  LƯU/GỬI MÃ CHO NGƯỜI NHẬN   │
│  Bấm [A] để mở tủ bỏ đồ      │
├──────────────────────────────┤
│ [C] Hủy              [A] MỞ TỦ│
└──────────────────────────────┘
```

- **Thành phần**:
  - Số ngăn tủ được phân bổ (Ví dụ: `NGĂN SỐ 2`).
  - Mã OTP 8 chữ số được chia cụm 4-4 dễ đọc (`8492 1053`).
  - Lời nhắc quan trọng: lưu hoặc gửi OTP cho người nhận.
  - Nhấn `[A]` để chuyển sang hướng dẫn và nhả chốt mở cửa ngăn tủ.

---

### Scene 5: Hướng Dẫn Bỏ / Lấy Đồ (SceneDoorGuide)

Màn hình hướng dẫn khi chốt khóa đã bật mở.

```
┌──────────────────────────────┐
│ NGĂN SỐ 2 ĐÃ MỞ              │
├──────────────────────────────┤
│                              │
│         ┌──┐   /             │  <- Hình đồ họa cửa mở
│         │  │  /              │
│         └──┘                 │
│                              │
│   1. Bỏ gói hàng vào ngăn    │
│   2. ĐÓNG CHẶT CỬA TỦ        │
│                              │
│   Thời gian còn lại: 45s     │  <- Đếm ngược timeout
├──────────────────────────────┤
│ Cửa sẽ tự khóa khi đóng      │
└──────────────────────────────┘
```

- **Thành phần**:
  - Hướng dẫn thao tác rõ ràng (Gửi đồ: bỏ đồ vào; Nhận đồ: lấy đồ ra).
  - Đồng hồ đếm ngược (45 giây). Nếu quá 45 giây chưa đóng cửa, còi buzzer sẽ phát tiếng bíp nhắc nhở.
  - Cảm biến công tắc hành trình (Limit Switch) phát hiện cửa đã đóng chặt -> Hệ thống tự động chuyển sang `SceneResult`.

---

### Scene 6: Nhập Mã OTP Lấy Đồ (SceneKeypad - Pick-up)

Xuất hiện khi người nhận bấm phím `[B] Nhận hàng`.

```
┌──────────────────────────────┐
│ NHẬN ĐỒ                      │
├──────────────────────────────┤
│ NHẬP MÃ OTP (8 SỐ):          │
│                              │
│   ┌──────────────────────┐   │
│   │  8 4 9 2  _ _ _ _    │   │  <- Ô nhập số hiển thị rõ
│   └──────────────────────┘   │
│                              │
│  Nhập đủ 8 số rồi bấm [#]    │
│                              │
├──────────────────────────────┤
│ [*] Xóa lùi     [#] XÁC NHẬN │
└──────────────────────────────┘
```

- **Thành phần**:
  - Dòng hiển thị 8 chữ số, tự động ngắt khoảng cách sau số thứ 4 để người dùng dễ nhìn.
  - Nhập số `0–9` để điền.
  - Bấm `*` để xóa từng số lùi lại.
  - Bấm `#` để gửi mã lên Server xác thực (bắt buộc Online 100%, nếu mất mạng đã bị chặn ngay từ màn hình chờ).

---

### Scene 7: Kết Quả Thành Công (SceneResult)

Hiển thị khi hoàn tất giao dịch và cửa tủ đã đóng kín.

```
┌──────────────────────────────┐
│ HOÀN TẤT                     │
├──────────────────────────────┤
│                              │
│           [ OK ]             │  <- Icon tích chữ V hoàn thành
│                              │
│     GIAO DỊCH THÀNH CÔNG     │
│                              │
│      Cửa đã đóng an toàn     │
│       Cảm ơn quý khách!      │
│                              │
├──────────────────────────────┤
│ Tự quay về màn hình chờ: 3s  │
└──────────────────────────────┘
```

- **Thành phần**:
  - Thông báo hoàn tất.
  - Tự động quay về `SceneIdle` sau 3 giây hoặc người dùng có thể bấm `#` để thoát ngay.

---

### Scene 8: Cảnh Báo / Báo Lỗi (SceneAlert)

Hiển thị khi có sự cố hoặc thao tác không hợp lệ.

```
┌──────────────────────────────┐
│ [!] CẢNH BÁO                 │
├──────────────────────────────┤
│                              │
│          / ! \               │  <- Tam giác cảnh báo
│                              │
│      MÃ OTP KHÔNG ĐÚNG!      │
│                              │
│   Vui lòng kiểm tra lại mã   │
│   (Còn lại: 2 lần thử)       │
│                              │
├──────────────────────────────┤
│ [*] Thử lại         [C] Thoát│
└──────────────────────────────┘
```

- **Các trường hợp hiển thị SceneAlert**:
  1. `Sai mã OTP`: Báo sai mã, hiển thị số lần còn lại được phép thử.
  2. `Mất mạng (Offline)`: "Mất kết nối máy chủ! Tủ tạm ngưng phục vụ. Vui lòng quay lại sau!" (Chặn hoàn toàn cả Gửi lẫn Nhận đồ).
  3. `Tủ hết chỗ`: "Toàn bộ 5 ngăn đều đã đầy. Quý khách vui lòng quay lại sau!"
  4. `Quên đóng cửa`: "Ngăn số X chưa được đóng! Vui lòng đóng chặt cửa tủ."

---

### Scene 9: Thông Tin Hỗ Trợ (SceneSupport)

Xuất hiện khi người dùng nhấn `[C] Hỗ trợ`.

```
┌──────────────────────────────┐
│ HỖ TRỢ KHÁCH HÀNG            │
├──────────────────────────────┤
│                              │
│  Mã trạm: SB-01 (HN)         │
│                              │
│  HOTLINE HỖ TRỢ 24/7:        │
│    1900 xxxx (Phím 1)        │
│                              │
│  ZALO OA HỖ TRỢ KỸ THUẬT:    │
│    0987.xxx.xxx              │
│                              │
├──────────────────────────────┤
│ [*] Quay lại màn hình chính  │
└──────────────────────────────┘
```

---

## 5. Bảng Tổng Hợp & Phân Kỳ Triển Khai Scene

| STT | Tên Scene | File Source | Giai đoạn | Vai trò |
|---|---|---|---|---|
| 1 | `SceneIdle` | `src/display/scenes/system/SceneIdle.cpp` | **MVP** | Màn hình chờ, hiển thị trạng thái trạm |
| 2 | `SceneBoxSelect` | `src/display/scenes/delivery/SceneBoxSelect.cpp` | **MVP** | Chọn kích thước ngăn khi gửi hàng |
| 3 | `SceneLoading` | `src/display/scenes/common/SceneLoading.cpp` | **MVP** | Animation xoay chờ Server cấp tủ/xác thực OTP |
| 4 | `SceneKeypad` | `src/display/scenes/delivery/SceneKeypad.cpp` | **MVP** | Bàn phím nhập OTP 8 số (nhận đồ) |
| 5 | `SceneDoorGuide` | `src/display/scenes/delivery/SceneDoorGuide.cpp` | **MVP** | Hướng dẫn mở ngăn, bỏ/lấy đồ, đóng cửa |
| 6 | `SceneResult` | `src/display/scenes/delivery/SceneResult.cpp` | **MVP** | Thông báo hoàn tất giao dịch |
| 7 | `SceneAlert` | `src/display/scenes/common/SceneAlert.cpp` | **MVP** | Báo lỗi (Sai OTP, Mất mạng, Kẹt cửa) |
| 8 | `SceneSupport` | `src/display/scenes/common/SceneSupport.cpp` | **MVP** | Thông tin hotline trạm |
| 9 | `ScenePayment` | `src/display/scenes/payment/ScenePayment.cpp` | **MVP** | Hiển thị VietQR do server tạo để người nhận thanh toán tổng phí; chỉ webhook server xác nhận thành công |
| 10 | `SceneOverdue` | `src/display/scenes/payment/SceneOverdue.cpp` | **MVP** | Thông báo quá hạn và chuyển người nhận sang thanh toán tổng phí lưu trữ |
| 11 | `SceneAdminAuth` | `src/display/scenes/admin/SceneAdminAuth.cpp` | **Roadmap** | Nhập mã PIN kỹ thuật viên tại chỗ |
| 12 | `SceneHome` | `src/display/scenes/admin/SceneHome.cpp` | **Roadmap** | Dashboard quản lý 5 ngăn cho kỹ thuật |
| 13 | `SceneSettings` | `src/display/scenes/admin/SceneSettings.cpp` | **Roadmap** | Cài đặt WiFi/Servo trực tiếp từ màn hình |

---

## 6. Hướng Dẫn Kỹ Thuật Khi Lập Trình (LVGL / TFT_eSPI)

1. **Bộ đệm hiển thị (Frame Buffer)**:
   - Với màn hình 240x240 16-bit màu (RGB565), 1 frame đầy đủ tốn `240 * 240 * 2 = 115.2 KB`.
   - Với ESP32-S3, nên khai báo bộ đệm vẽ dòng (line buffer) hoặc bộ đệm 1/8 màn hình (khoảng `14.4 KB` SRAM) để tiết kiệm bộ nhớ:
     ```cpp
     static lv_color_t buf[240 * 30]; // 30 dòng quét
     ```
2. **Bảng màu Monochrome**:
   ```cpp
   #define COLOR_BG    lv_color_hex(0x000000) // Đen tuyền
   #define COLOR_FG    lv_color_hex(0xFFFFFF) // Trắng tinh
   #define COLOR_MUTED lv_color_hex(0x808080) // Xám trung tính (dành cho đường viền mờ)
   ```
3. **Kích thước Font gợi ý**:
   - Tiêu đề / Topbar: `&lv_font_montserrat_14`
   - Nhãn nút bấm / Hướng dẫn: `&lv_font_montserrat_16`
   - Mã số OTP 8 số: `&lv_font_montserrat_24` hoặc `&lv_font_montserrat_28`
