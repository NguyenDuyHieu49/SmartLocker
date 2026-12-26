#include "WebServerService.h"
#include "NetworkManager.h"
#include "../storage/StorageManager.h"
#include "../devices/DeviceManager.h"
#include "MqttService.h"
#include "SystemConfig.h"
#include "NetworkConfig.h"
#include <ArduinoJson.h>
#include <WiFi.h>

static const char PAGE_INDEX[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>SmartBox - Cấu Hình Thiết Bị</title>
  <style>
    :root {
      --bg: #0f172a;
      --card-bg: #1e293b;
      --border: #334155;
      --text: #f8fafc;
      --text-muted: #94a3b8;
      --primary: #38bdf8;
      --primary-hover: #0284c7;
      --success: #22c55e;
      --danger: #ef4444;
      --warning: #f59e0b;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      background-color: var(--bg);
      color: var(--text);
      line-height: 1.5;
      padding: 12px;
      max-width: 1040px;
      margin: 0 auto;
    }
    @media (min-width: 768px) {
      body {
        padding: 24px 20px;
      }
    }
    header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      flex-wrap: wrap;
      gap: 12px;
      margin-bottom: 20px;
      padding-bottom: 12px;
      border-bottom: 1px solid var(--border);
    }
    h1 { font-size: 1.35rem; color: var(--primary); }
    .badge {
      display: inline-block;
      padding: 3px 10px;
      border-radius: 999px;
      font-size: 0.75rem;
      font-weight: 600;
      margin-top: 4px;
    }
    .badge-online { background-color: rgba(34, 197, 94, 0.2); color: var(--success); }
    .badge-ap { background-color: rgba(245, 158, 11, 0.2); color: var(--warning); }
    
    /* Responsive Grid Layout */
    .dashboard-grid {
      display: grid;
      grid-template-columns: 1fr;
      gap: 16px;
    }
    @media (min-width: 768px) {
      .dashboard-grid {
        grid-template-columns: repeat(2, 1fr);
        align-items: start;
      }
      .col-span-full {
        grid-column: 1 / -1;
      }
    }

    .card {
      background-color: var(--card-bg);
      border: 1px solid var(--border);
      border-radius: 10px;
      padding: 16px;
      margin-bottom: 0;
      box-shadow: 0 4px 6px -1px rgba(0, 0, 0, 0.1), 0 2px 4px -2px rgba(0, 0, 0, 0.1);
    }
    #loginCard {
      max-width: 420px;
      margin: 30px auto;
    }
    .card-title {
      font-size: 1rem;
      font-weight: 600;
      margin-bottom: 12px;
      color: var(--text);
      display: flex;
      justify-content: space-between;
      align-items: center;
    }
    .boxes-grid {
      display: grid;
      grid-template-columns: repeat(2, 1fr);
      gap: 10px;
    }
    @media (min-width: 480px) {
      .boxes-grid {
        grid-template-columns: repeat(4, 1fr);
      }
    }
    .box-item {
      background: #0f172a;
      border: 1px solid var(--border);
      border-radius: 8px;
      padding: 12px 8px;
      text-align: center;
      transition: border-color 0.15s;
    }
    .box-item:hover {
      border-color: #475569;
    }
    .box-item .name { font-size: 0.82rem; color: var(--text-muted); }
    .box-item .status { font-weight: 700; font-size: 0.95rem; margin-top: 4px; }
    .status-closed { color: var(--success); }
    .status-open { color: var(--danger); }
    .form-group {
      margin-bottom: 12px;
    }
    label {
      display: block;
      font-size: 0.82rem;
      color: var(--text-muted);
      margin-bottom: 5px;
    }
    input, select {
      width: 100%;
      padding: 10px 12px;
      background: #0f172a;
      border: 1px solid var(--border);
      border-radius: 6px;
      color: var(--text);
      font-size: 15px; /* Giữ >= 15px tránh iOS Safari zoom màn hình */
      outline: none;
      transition: border-color 0.15s;
    }
    input:focus, select:focus {
      border-color: var(--primary);
    }
    .btn {
      display: inline-flex;
      align-items: center;
      justify-content: center;
      width: 100%;
      min-height: 42px; /* Chuẩn touch-target công thái học cho mobile */
      padding: 10px 14px;
      background: var(--primary);
      color: #0f172a;
      font-weight: 600;
      font-size: 0.9rem;
      border: none;
      border-radius: 6px;
      cursor: pointer;
      text-align: center;
      transition: background 0.15s, transform 0.08s;
      -webkit-tap-highlight-color: transparent;
    }
    .btn:hover { background: var(--primary-hover); }
    .btn:active { transform: scale(0.98); }
    .btn-secondary {
      background: #334155;
      color: var(--text);
    }
    .btn-secondary:hover { background: #475569; }
    .btn-danger {
      background: var(--danger);
      color: #fff;
    }
    .btn-danger:hover { background: #dc2626; }
    .btn-warning {
      background: var(--warning);
      color: #0f172a;
      font-weight: 700;
    }
    .btn-warning:hover { background: #d97706; }
    .saved-list {
      display: flex;
      flex-direction: column;
      gap: 8px;
      margin-top: 6px;
      margin-bottom: 12px;
    }
    .saved-item {
      display: flex;
      align-items: center;
      justify-content: space-between;
      background: #0f172a;
      padding: 8px 10px;
      border-radius: 6px;
      border: 1px solid var(--border);
      gap: 8px;
    }
    .saved-item .ssid-name {
      font-weight: 500;
      font-size: 0.85rem;
      color: var(--text);
      word-break: break-all;
    }
    .btn-sm {
      padding: 6px 12px;
      font-size: 0.78rem;
      min-height: 32px;
      width: auto;
      border-radius: 4px;
    }
    .btn-row {
      display: flex;
      gap: 8px;
      margin-top: 8px;
    }
    .btn-row .btn { flex: 1; min-width: 75px; }
    @media (max-width: 360px) {
      .btn-row {
        flex-direction: column;
      }
    }
    .toast {
      padding: 10px 14px;
      border-radius: 6px;
      margin-bottom: 14px;
      font-size: 0.85rem;
      display: none;
    }
    .toast-success { background: rgba(34, 197, 94, 0.2); border: 1px solid var(--success); color: var(--success); }
    .toast-error { background: rgba(239, 68, 68, 0.2); border: 1px solid var(--danger); color: var(--danger); }
    .info-list {
      display: grid;
      grid-template-columns: repeat(2, 1fr);
      gap: 10px;
      font-size: 0.82rem;
    }
    @media (min-width: 600px) {
      .info-list {
        grid-template-columns: repeat(4, 1fr);
      }
    }
    .info-list div {
      background: #0f172a;
      padding: 10px 12px;
      border-radius: 6px;
      border: 1px solid var(--border);
    }
    .info-list span { color: var(--text-muted); display: block; font-size: 0.72rem; margin-bottom: 2px; }
  </style>
</head>
<body>
  <header style="display:flex; justify-content:space-between; align-items:center;">
    <div>
      <h1 style="text-align:left;">SmartBox ESP32-S3</h1>
      <div>
        <span id="devId" style="font-size: 0.82rem; color: var(--text-muted);">Đang kết nối...</span>
        <span id="statusBadge" class="badge badge-ap">AP MODE</span>
      </div>
    </div>
    <button id="logoutBtn" class="btn btn-secondary btn-sm" style="display:none; width:auto;" onclick="doLogout()">Đăng Xuất</button>
  </header>

  <div id="toast" class="toast"></div>

  <!-- Form Đăng Nhập Quản Trị Viên (admin/admin) -->
  <div id="loginCard" class="card" style="margin-top:20px;">
    <div class="card-title">🔐 Đăng Nhập Quản Trị Viên</div>
    <p style="font-size:0.85rem; color:var(--text-muted); margin-bottom:14px;">
      Vui lòng đăng nhập để xem trạng thái và cấu hình tủ SmartBox.
    </p>
    <div class="form-group">
      <label>Tài khoản:</label>
      <input type="text" id="loginUser" placeholder="Tài khoản (admin)" value="admin">
    </div>
    <div class="form-group">
      <label>Mật khẩu:</label>
      <input type="password" id="loginPass" placeholder="Mật khẩu (admin)" value="admin">
    </div>
    <button class="btn" onclick="doLogin()">Đăng Nhập</button>
  </div>

  <!-- Nội dung cấu hình chính (Chỉ hiển thị sau khi đăng nhập thành công) -->
  <div id="mainDashboard" style="display:none;">
    <div class="dashboard-grid">
      <!-- 1. Trạng Thái 4 Ngăn Chứa Đồ -->
      <div class="card">
        <div class="card-title">
          <span>Trạng Thái 4 Ngăn Chứa Đồ</span>
          <span style="font-size:0.75rem; color:var(--text-muted);">Tự làm mới 2s</span>
        </div>
        <div class="boxes-grid" id="boxesGrid">
          <div class="box-item"><div class="name">Ngăn 1</div><div class="status">--</div></div>
          <div class="box-item"><div class="name">Ngăn 2</div><div class="status">--</div></div>
          <div class="box-item"><div class="name">Ngăn 3</div><div class="status">--</div></div>
          <div class="box-item"><div class="name">Ngăn 4</div><div class="status">--</div></div>
        </div>
      </div>

      <!-- 2. Tủ Kỹ Thuật (Bảo Trì) -->
      <div class="card" style="border-left: 4px solid var(--warning);">
        <div class="card-title">
          <span>🛠️ Tủ Kỹ Thuật (Bảo Trì)</span>
          <span id="techDoorBadge" class="status-closed" style="font-size:0.85rem; font-weight:700;">ĐÃ ĐÓNG</span>
        </div>
        <p style="font-size:0.82rem; color:var(--text-muted); margin-bottom:12px;">
          Kênh servo 5 (cửa kỹ thuật hệ thống), không dùng làm ngăn gửi đồ của khách.
        </p>
        <div style="display:flex; justify-content:space-between; align-items:center; background:#0f172a; padding:10px 12px; border-radius:8px; border:1px solid var(--border); margin-bottom:12px;">
          <div>
            <div style="font-size:0.85rem; font-weight:600;">Cảm biến cửa kỹ thuật:</div>
            <div id="techDoorDetail" style="font-size:0.8rem; color:var(--text-muted);">Đang cập nhật...</div>
          </div>
          <div id="techDoorStatus" class="status-closed" style="font-size:1rem; font-weight:700;">
            ĐÃ ĐÓNG
          </div>
        </div>
        <button class="btn btn-warning" onclick="openTechDoor()">
          🔓 Mở Tủ Kỹ Thuật
        </button>
      </div>

      <!-- 3. Cấu Hình WiFi -->
      <div class="card">
        <div class="card-title">Cấu Hình Mạng WiFi</div>
        
        <!-- Mục WiFi đã lưu (chuyển nhanh không cần nhập lại pass) -->
        <div style="margin-bottom: 12px;">
          <label style="display:flex; justify-content:space-between; align-items:center;">
            <span style="font-weight:600; color:var(--primary);">WiFi Đã Lưu (Chuyển nhanh):</span>
            <span id="savedCount" style="font-size:0.75rem; color:var(--text-muted);">0 mạng</span>
          </label>
          <div id="savedWifiList" class="saved-list">
            <div style="font-size:0.8rem; color:var(--text-muted); font-style:italic;">Chưa có WiFi nào được lưu</div>
          </div>
        </div>
        <hr style="border:0; border-top:1px solid var(--border); margin:12px 0;">

        <div class="form-group">
          <label>Thêm / Kết Nối WiFi Mới:</label>
          <div style="display:flex; gap:6px;">
            <input type="text" id="wifiSsid" placeholder="Nhập hoặc quét WiFi">
            <button type="button" class="btn btn-secondary" style="width:auto; white-space:nowrap; padding:0 16px;" onclick="scanWifi()">Quét</button>
          </div>
          <select id="wifiList" style="display:none; margin-top:6px;" onchange="selectScannedWifi(this.value)">
            <option value="">-- Chọn WiFi từ danh sách --</option>
          </select>
        </div>
        <div class="form-group">
          <label>Mật khẩu WiFi:</label>
          <input type="password" id="wifiPass" placeholder="Nhập mật khẩu WiFi">
        </div>
        <button class="btn" onclick="saveWifi()">Lưu & Kết Nối</button>
      </div>

      <!-- 4. Căn Chỉnh Servo -->
      <div class="card">
        <div class="card-title">Căn Chỉnh Góc Servo Khóa</div>
        <div class="form-group">
          <label>Chọn ngăn tủ / cửa:</label>
          <select id="servoBox" onchange="loadServoBoxAngles()">
            <option value="0">Ngăn 1 (Chứa đồ)</option>
            <option value="1">Ngăn 2 (Chứa đồ)</option>
            <option value="2">Ngăn 3 (Chứa đồ)</option>
            <option value="3">Ngăn 4 (Chứa đồ)</option>
            <option value="4">🛠️ Cửa kỹ thuật (Kênh 5)</option>
          </select>
        </div>
        <div class="form-group">
          <label>Góc Khóa (Độ: 0 - 180):</label>
          <input type="number" id="servoLock" min="0" max="180" value="0">
        </div>
        <div class="form-group">
          <label>Góc Mở Chốt (Độ: 0 - 180):</label>
          <input type="number" id="servoUnlock" min="0" max="180" value="90">
        </div>
        <div class="btn-row">
          <button class="btn btn-secondary" onclick="testServo('test_unlock')">Test Mở</button>
          <button class="btn btn-secondary" onclick="testServo('test_lock')">Test Khóa</button>
          <button class="btn" onclick="testServo('save')">Lưu Cài Đặt</button>
        </div>
      </div>

      <!-- 5. Cấu Hình MQTT Broker (KTV) -->
      <div class="card">
        <div class="card-title">
          <span>📡 Cấu Hình MQTT Broker</span>
          <span id="mqttStatusBadge" class="badge badge-ap">Chưa kết nối</span>
        </div>
        <p style="font-size:0.82rem; color:var(--text-muted); margin-bottom:12px;">
          Tùy chỉnh máy chủ MQTT kết nối với Backend điều phối.
        </p>
        <div class="form-group">
          <label>Địa chỉ Broker (Host/IP):</label>
          <input type="text" id="mqttHost" placeholder="Ví dụ: 192.168.1.64 hoặc broker.emqx.io">
        </div>
        <div class="form-group">
          <label>Cổng kết nối (Port):</label>
          <input type="number" id="mqttPort" placeholder="1883" value="1883">
        </div>
        <div class="form-group">
          <label>Mã thiết bị (Device ID):</label>
          <input type="text" id="mqttDevId" placeholder="Ví dụ: SB-001" value="SB-001">
        </div>
        <div class="form-group">
          <label>Tài khoản MQTT (nếu có):</label>
          <input type="text" id="mqttUser" placeholder="Để trống nếu không có">
        </div>
        <div class="form-group">
          <label>Mật khẩu MQTT (nếu có):</label>
          <input type="password" id="mqttPass" placeholder="Để trống nếu không có">
        </div>
        <button class="btn" onclick="saveMqttConfig()">Lưu & Kết Nối MQTT</button>
      </div>

      <!-- 6. Thông Tin & Thao Tác Hệ Thống -->
      <div class="card col-span-full">
        <div class="card-title">Thông Tin Hệ Thống</div>
        <div class="info-list">
          <div><span>Địa chỉ IP</span><strong id="infoIp">--</strong></div>
          <div><span>Cường độ tín hiệu</span><strong id="infoRssi">--</strong></div>
          <div><span>Bộ nhớ RAM trống</span><strong id="infoHeap">--</strong></div>
          <div><span>Thời gian hoạt động</span><strong id="infoUptime">--</strong></div>
        </div>
        <div style="margin-top:14px;">
          <button class="btn btn-danger" onclick="rebootEsp()">Khởi Động Lại Thiết Bị</button>
        </div>
      </div>
    </div>
  </div>

  <script>
    let boxesData = [];

    function showToast(msg, isError = false) {
      const t = document.getElementById('toast');
      t.innerText = msg;
      t.className = 'toast ' + (isError ? 'toast-error' : 'toast-success');
      t.style.display = 'block';
      setTimeout(() => { t.style.display = 'none'; }, 4000);
    }

    async function doLogin() {
      const user = document.getElementById('loginUser').value.trim();
      const pass = document.getElementById('loginPass').value;
      if (!user || !pass) {
        showToast('Vui lòng nhập tài khoản và mật khẩu!', true);
        return;
      }
      try {
        const res = await fetch('/api/login', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ user, pass })
        });
        if (res.ok) {
          showToast('Đăng nhập thành công!');
          document.getElementById('loginCard').style.display = 'none';
          document.getElementById('mainDashboard').style.display = 'block';
          document.getElementById('logoutBtn').style.display = 'block';
          fetchStatus();
          loadSavedWifi();
          loadMqttConfig();
        } else {
          showToast('Sai tài khoản hoặc mật khẩu!', true);
        }
      } catch (e) {
        showToast('Lỗi gửi yêu cầu đăng nhập!', true);
      }
    }

    async function doLogout() {
      try {
        await fetch('/api/logout', { method: 'POST' });
      } catch (e) {}
      document.getElementById('loginCard').style.display = 'block';
      document.getElementById('mainDashboard').style.display = 'none';
      document.getElementById('logoutBtn').style.display = 'none';
      showToast('Đã đăng xuất.');
    }

    async function fetchStatus() {
      try {
        const res = await fetch('/api/status');
        if (res.status === 401) {
          document.getElementById('loginCard').style.display = 'block';
          document.getElementById('mainDashboard').style.display = 'none';
          document.getElementById('logoutBtn').style.display = 'none';
          return;
        }
        if (!res.ok) return;
        document.getElementById('loginCard').style.display = 'none';
        document.getElementById('mainDashboard').style.display = 'block';
        document.getElementById('logoutBtn').style.display = 'block';
        const d = await res.json();
        
        document.getElementById('devId').innerText = 'Mã tủ: ' + d.device_id;
        
        const badge = document.getElementById('statusBadge');
        if (d.wifi && d.wifi.connected) {
          badge.className = 'badge badge-online';
          badge.innerText = 'ONLINE (' + (d.wifi.ssid || '') + ')';
        } else {
          badge.className = 'badge badge-ap';
          badge.innerText = 'AP MODE';
        }

        const mqBadge = document.getElementById('mqttStatusBadge');
        if (mqBadge) {
          if (d.mqtt_connected) {
            mqBadge.className = 'badge badge-online';
            mqBadge.innerText = 'Đã kết nối';
          } else {
            mqBadge.className = 'badge badge-ap';
            mqBadge.innerText = 'Chưa kết nối';
          }
        }

        document.getElementById('infoIp').innerText = (d.wifi && d.wifi.ip) ? d.wifi.ip : '--';
        document.getElementById('infoRssi').innerText = (d.wifi && d.wifi.rssi) ? d.wifi.rssi + ' dBm' : '--';
        document.getElementById('infoHeap').innerText = d.free_heap ? Math.round(d.free_heap / 1024) + ' KB' : '--';
        
        const s = d.uptime_s || 0;
        const h = Math.floor(s / 3600);
        const m = Math.floor((s % 3600) / 60);
        document.getElementById('infoUptime').innerText = `${h}h ${m}m ${s % 60}s`;

        if (Array.isArray(d.boxes)) {
          boxesData = d.boxes;
          const grid = document.getElementById('boxesGrid');
          grid.innerHTML = '';
          d.boxes.forEach(b => {
            const isClosed = b.door_closed;
            if (b.box < 4) {
              grid.innerHTML += `
                <div class="box-item">
                  <div class="name">Ngăn ${b.box + 1} (${b.size || 'S'})</div>
                  <div class="status ${isClosed ? 'status-closed' : 'status-open'}">
                    ${isClosed ? 'ĐÃ ĐÓNG' : 'ĐANG MỞ'}
                  </div>
                  <div style="font-size:0.68rem; color:var(--text-muted); margin:6px 0 4px; line-height:1.3; text-align:left; background:rgba(0,0,0,0.25); padding:4px 6px; border-radius:4px;">
                    <div>1 ngày: <b>${(b.base_price || 0).toLocaleString()}đ</b></div>
                    <div>Từ ngày 2: +${(b.overdue_price_per_day || 0).toLocaleString()}đ/d</div>
                    <div>Tối đa: ${b.max_overdue_days || 3} ngày</div>
                  </div>
                  <div style="display:flex; gap:6px; margin-top:8px;">
                    <button class="btn btn-secondary btn-sm" style="flex:1; font-size:0.72rem; padding:4px 2px;" onclick="techOpenBox(${b.box})">Mở thu hồi</button>
                    <button class="btn btn-sm" style="flex:1; font-size:0.72rem; padding:4px 2px;" onclick="techConfirmClear(${b.box})">Làm trống</button>
                  </div>
                </div>
              `;
            } else if (b.box === 4) {
              const techBadge = document.getElementById('techDoorBadge');
              const techStatus = document.getElementById('techDoorStatus');
              const techDetail = document.getElementById('techDoorDetail');
              if (techBadge) {
                techBadge.className = isClosed ? 'status-closed' : 'status-open';
                techBadge.innerText = isClosed ? 'ĐÃ ĐÓNG' : 'ĐANG MỞ';
              }
              if (techStatus) {
                techStatus.className = isClosed ? 'status-closed' : 'status-open';
                techStatus.innerText = isClosed ? 'ĐÃ ĐÓNG' : 'ĐANG MỞ';
              }
              if (techDetail) {
                techDetail.innerText = isClosed ? 'Cửa tủ đã đóng chốt an toàn' : 'Cửa tủ đang mở hoặc chưa đóng khít';
              }
            }
          });
        }
      } catch (e) {
        console.error(e);
      }
    }

    async function techOpenBox(b) {
      if (!confirm(`Xác nhận mở chốt ngăn ${b + 1} để thu hồi đơn hàng?`)) return;
      showToast(`Đang mở ngăn ${b + 1}...`);
      try {
        const res = await fetch('/api/technician/retrieve-open', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ box: b })
        });
        const d = await res.json();
        if (d.success) showToast(d.message || `Đã mở ngăn ${b + 1}!`);
        else showToast(d.error || 'Lỗi khi mở ngăn', true);
        fetchStatus();
      } catch (e) {
        showToast('Lỗi kết nối khi mở ngăn', true);
      }
    }

    async function techConfirmClear(b) {
      if (!confirm(`Xác nhận đã lấy hàng và đóng cửa ngăn ${b + 1}? Hệ thống sẽ giải phóng ngăn tủ về trạng thái sẵn sàng.`)) return;
      showToast(`Đang kiểm tra và giải phóng ngăn ${b + 1}...`);
      try {
        const res = await fetch('/api/technician/confirm-cleared', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ box: b })
        });
        const d = await res.json();
        if (d.success) {
          showToast(d.message || `Đã giải phóng ngăn ${b + 1} thành công!`);
        } else {
          showToast(d.error || 'Cửa ngăn tủ chưa đóng khít!', true);
        }
        fetchStatus();
      } catch (e) {
        showToast('Lỗi kết nối khi xác nhận', true);
      }
    }

    async function openTechDoor() {
      if (!confirm('Xác nhận mở chốt Cửa Tủ Kỹ Thuật (Kênh 5)?')) return;
      showToast('Đang gửi lệnh mở chốt cửa kỹ thuật...');
      try {
        const res = await fetch('/api/door/tech/open', {
          method: 'POST'
        });
        const d = await res.json();
        if (d.success) {
          showToast(d.message || 'Đã mở chốt cửa kỹ thuật!');
        } else {
          showToast(d.error || 'Không thể mở cửa kỹ thuật!', true);
        }
        fetchStatus();
      } catch (e) {
        showToast('Lỗi khi gửi lệnh mở cửa kỹ thuật!', true);
      }
    }

    function loadServoBoxAngles() {
      const idx = parseInt(document.getElementById('servoBox').value, 10);
      const b = boxesData.find(x => x.box === idx);
      if (b) {
        if (b.lock_angle !== undefined) document.getElementById('servoLock').value = b.lock_angle;
        if (b.unlock_angle !== undefined) document.getElementById('servoUnlock').value = b.unlock_angle;
      }
    }

    async function scanWifi() {
      showToast('Đang quét mạng WiFi xung quanh...');
      try {
        const res = await fetch('/api/wifi/scan');
        const list = await res.json();
        const sel = document.getElementById('wifiList');
        sel.innerHTML = '<option value="">-- Chọn WiFi từ danh sách --</option>';
        if (Array.isArray(list) && list.length > 0) {
          list.forEach(w => {
            sel.innerHTML += `<option value="${w.ssid}">${w.ssid} (${w.rssi} dBm)</option>`;
          });
          sel.style.display = 'block';
          showToast(`Tìm thấy ${list.length} mạng WiFi.`);
        } else {
          showToast('Không tìm thấy mạng nào.', true);
        }
      } catch (e) {
        showToast('Lỗi khi quét WiFi.', true);
      }
    }

    function selectScannedWifi(ssid) {
      if (ssid) document.getElementById('wifiSsid').value = ssid;
    }

    async function loadSavedWifi() {
      try {
        const res = await fetch('/api/wifi/saved');
        const list = await res.json();
        const container = document.getElementById('savedWifiList');
        const countSpan = document.getElementById('savedCount');
        if (Array.isArray(list) && list.length > 0) {
          countSpan.innerText = list.length + ' mạng';
          container.innerHTML = '';
          list.forEach(w => {
            container.innerHTML += `
              <div class="saved-item">
                <span class="ssid-name">${w.ssid}</span>
                <div style="display:flex; gap:6px;">
                  <button class="btn btn-sm" onclick="connectSavedWifi('${w.ssid}')">Kết Nối</button>
                  <button class="btn btn-secondary btn-sm" style="color:var(--danger);" onclick="deleteSavedWifi('${w.ssid}')">✕</button>
                </div>
              </div>
            `;
          });
        } else {
          countSpan.innerText = '0 mạng';
          container.innerHTML = '<div style="font-size:0.8rem; color:var(--text-muted); font-style:italic;">Chưa có WiFi nào được lưu</div>';
        }
      } catch (e) {
        console.error(e);
      }
    }

    async function connectSavedWifi(ssid) {
      showToast('Đang kết nối tới: ' + ssid + '...');
      try {
        const res = await fetch('/api/wifi/connect-saved', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ ssid })
        });
        const d = await res.json();
        showToast(d.message || ('Đang kết nối tới ' + ssid));
      } catch (e) {
        showToast('Lỗi gửi lệnh kết nối!', true);
      }
    }

    async function deleteSavedWifi(ssid) {
      if (!confirm('Xoá mạng "' + ssid + '" khỏi danh sách đã lưu?')) return;
      try {
        const res = await fetch('/api/wifi/delete-saved', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ ssid })
        });
        showToast('Đã xoá mạng: ' + ssid);
        loadSavedWifi();
      } catch (e) {
        showToast('Lỗi khi xoá mạng!', true);
      }
    }

    async function saveWifi() {
      const ssid = document.getElementById('wifiSsid').value.trim();
      const password = document.getElementById('wifiPass').value;
      if (!ssid) {
        showToast('Vui lòng nhập tên WiFi (SSID)!', true);
        return;
      }
      showToast('Đang lưu cấu hình và kết nối...');
      try {
        const res = await fetch('/api/wifi', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ ssid, password })
        });
        const d = await res.json();
        showToast(d.message || 'Đã lưu cấu hình WiFi!');
        loadSavedWifi();
      } catch (e) {
        showToast('Lỗi gửi cấu hình WiFi.', true);
      }
    }

    async function testServo(action) {
      const box = parseInt(document.getElementById('servoBox').value, 10);
      const lock_angle = parseInt(document.getElementById('servoLock').value, 10);
      const unlock_angle = parseInt(document.getElementById('servoUnlock').value, 10);

      try {
        const res = await fetch('/api/servo/calib', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ box, lock_angle, unlock_angle, action })
        });
        const d = await res.json();
        const targetName = (box === 4) ? 'Cửa kỹ thuật' : `Ngăn ${box + 1}`;
        if (action === 'save') {
          showToast(`Đã lưu góc quay ${targetName}!`);
        } else {
          showToast(`Đã kích hoạt thử nghiệm cho ${targetName}.`);
        }
      } catch (e) {
        showToast('Lỗi gửi lệnh điều khiển servo.', true);
      }
    }

    async function loadMqttConfig() {
      try {
        const res = await fetch('/api/mqtt');
        if (res.ok) {
          const d = await res.json();
          document.getElementById('mqttHost').value = d.broker || '';
          document.getElementById('mqttPort').value = d.port || 1883;
          document.getElementById('mqttDevId').value = d.device_id || 'SB-001';
          document.getElementById('mqttUser').value = d.user || '';
          document.getElementById('mqttPass').value = d.pass || '';
          const b = document.getElementById('mqttStatusBadge');
          if (b) {
            b.className = d.connected ? 'badge badge-online' : 'badge badge-ap';
            b.innerText = d.connected ? 'Đã kết nối' : 'Chưa kết nối';
          }
        }
      } catch (e) {}
    }

    async function saveMqttConfig() {
      const broker = document.getElementById('mqttHost').value.trim();
      const port = parseInt(document.getElementById('mqttPort').value, 10) || 1883;
      const device_id = document.getElementById('mqttDevId').value.trim() || 'SB-001';
      const user = document.getElementById('mqttUser').value.trim();
      const pass = document.getElementById('mqttPass').value;

      if (!broker) {
        showToast('Vui lòng nhập địa chỉ MQTT Broker!', true);
        return;
      }
      showToast('Đang lưu và kết nối lại MQTT...');
      try {
        const res = await fetch('/api/mqtt', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ broker, port, device_id, user, pass })
        });
        const d = await res.json();
        if (res.ok && d.success) {
          showToast(d.message || 'Đã lưu cấu hình MQTT!');
          setTimeout(loadMqttConfig, 1500);
        } else {
          showToast(d.error || 'Lỗi lưu MQTT', true);
        }
      } catch (e) {
        showToast('Lỗi gửi cấu hình MQTT!', true);
      }
    }

    async function rebootEsp() {
      if (!confirm('Bạn có chắc chắn muốn khởi động lại thiết bị không?')) return;
      try {
        await fetch('/api/reboot', { method: 'POST' });
        showToast('Đang khởi động lại... Vui lòng chờ 5-10 giây.');
      } catch (e) {
        showToast('Đã gửi lệnh khởi động lại.');
      }
    }

    // Tự động làm mới trạng thái và danh sách WiFi đã lưu
    fetchStatus();
    loadSavedWifi();
    loadMqttConfig();
    setInterval(fetchStatus, 2000);
  </script>
</body>
</html>
)rawliteral";

WebServerService::WebServerService()
    : _server(80),
      _netMgr(nullptr),
      _storageMgr(nullptr),
      _devMgr(nullptr),
      _mqttMgr(nullptr),
      _rebootTime(0),
      _pendingReboot(false) {}

void WebServerService::init(NetworkManager* netMgr, 
                            StorageManager* storageMgr, 
                            DeviceManager* devMgr,
                            MqttService* mqttMgr) {
    _netMgr = netMgr;
    _storageMgr = storageMgr;
    _devMgr = devMgr;
    _mqttMgr = mqttMgr;
    _pendingReboot = false;

    // Cho phép đọc Cookie từ header HTTP để xác thực phiên đăng nhập
    const char* headerkeys[] = {"Cookie"};
    _server.collectHeaders(headerkeys, 1);

    registerRoutes();
    _server.begin();
    Serial.println(F("[WebServer] Dịch vụ WebServer khởi tạo thành công trên cổng 80 (Đã bảo vệ bằng đăng nhập admin)."));
}

void WebServerService::registerRoutes() {
    _server.on("/", HTTP_GET, [this]() { handleRoot(); });
    _server.on("/api/login", HTTP_POST, [this]() { handlePostLogin(); });
    _server.on("/api/logout", HTTP_POST, [this]() { handlePostLogout(); });
    _server.on("/api/status", HTTP_GET, [this]() { handleGetStatus(); });
    _server.on("/api/wifi/scan", HTTP_GET, [this]() { handleWifiScan(); });
    _server.on("/api/wifi/saved", HTTP_GET, [this]() { handleGetSavedWifi(); });
    _server.on("/api/wifi/connect-saved", HTTP_POST, [this]() { handlePostConnectSaved(); });
    _server.on("/api/wifi/delete-saved", HTTP_POST, [this]() { handlePostDeleteSaved(); });
    _server.on("/api/wifi", HTTP_POST, [this]() { handlePostWifi(); });
    _server.on("/api/mqtt", HTTP_GET, [this]() { handleGetMqtt(); });
    _server.on("/api/mqtt", HTTP_POST, [this]() { handlePostMqtt(); });
    _server.on("/api/servo/calib", HTTP_POST, [this]() { handlePostServoCalib(); });
    _server.on("/api/door/tech/open", HTTP_POST, [this]() { handlePostTechDoorOpen(); });
    _server.on("/api/technician/retrieve-open", HTTP_POST, [this]() { handlePostTechRetrieveOpen(); });
    _server.on("/api/technician/confirm-cleared", HTTP_POST, [this]() { handlePostTechConfirmCleared(); });
    _server.on("/api/reboot", HTTP_POST, [this]() { handlePostReboot(); });

    // Hỗ trợ Captive Portal tự động mở trang web trên iOS, Android, Windows
    _server.on("/generate_204", HTTP_GET, [this]() { handleRoot(); });
    _server.on("/gen_204", HTTP_GET, [this]() { handleRoot(); });
    _server.on("/hotspot-detect.html", HTTP_GET, [this]() { handleRoot(); });
    _server.on("/canonical.html", HTTP_GET, [this]() { handleRoot(); });
    _server.on("/connecttest.txt", HTTP_GET, [this]() { handleRoot(); });
    _server.on("/ncsi.txt", HTTP_GET, [this]() { handleRoot(); });

    _server.onNotFound([this]() { handleNotFound(); });
}

bool WebServerService::checkAuth() {
    // 1. Kiểm tra cookie phiên đăng nhập
    if (_server.hasHeader("Cookie") && _server.header("Cookie").indexOf("sb_auth=admin") >= 0) {
        return true;
    }
    // 2. Hỗ trợ HTTP Basic Auth qua header (tiện cho curl hoặc API tools)
    if (_server.authenticate("admin", "admin")) {
        return true;
    }
    return false;
}

void WebServerService::handlePostLogin() {
    String user = "";
    String pass = "";

    if (_server.hasArg("plain")) {
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, _server.arg("plain"));
        if (!err) {
            if (!doc["user"].isNull()) user = doc["user"].as<String>();
            if (!doc["pass"].isNull()) pass = doc["pass"].as<String>();
        }
    } else {
        if (_server.hasArg("user")) user = _server.arg("user");
        if (_server.hasArg("pass")) pass = _server.arg("pass");
    }

    if (user == "admin" && pass == "admin") {
        _server.sendHeader("Set-Cookie", "sb_auth=admin; Path=/; Max-Age=86400");
        _server.send(200, "application/json", "{\"success\":true,\"message\":\"Đăng nhập thành công!\"}");
    } else {
        _server.send(401, "application/json", "{\"success\":false,\"error\":\"Sai tài khoản hoặc mật khẩu!\"}");
    }
}

void WebServerService::handlePostLogout() {
    _server.sendHeader("Set-Cookie", "sb_auth=; Path=/; Max-Age=0");
    _server.send(200, "application/json", "{\"success\":true,\"message\":\"Đã đăng xuất\"}");
}

void WebServerService::handleRoot() {
    _server.send_P(200, "text/html", PAGE_INDEX);
}

void WebServerService::handleGetStatus() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }

    JsonDocument doc;

    doc["device_id"] = _mqttMgr ? _mqttMgr->getDeviceId() : (_netMgr ? _netMgr->getDeviceId() : "SB-ESP32");
    doc["firmware"] = "1.0.0";
    doc["uptime_s"] = millis() / 1000;
    doc["free_heap"] = ESP.getFreeHeap();
    doc["mqtt_connected"] = _mqttMgr ? _mqttMgr->isConnected() : false;

    JsonObject wifi = doc["wifi"].to<JsonObject>();
    wifi["connected"] = _netMgr ? _netMgr->isConnected() : false;
    wifi["mode"] = _netMgr ? (_netMgr->isApMode() ? "AP" : "STA") : "OFF";
    wifi["ssid"] = _netMgr ? _netMgr->getSSID() : "";
    wifi["ip"] = _netMgr ? _netMgr->getIP() : "";
    wifi["rssi"] = _netMgr ? _netMgr->getRSSI() : 0;

    JsonArray boxes = doc["boxes"].to<JsonArray>();
    for (uint8_t i = 0; i < TOTAL_BOXES; i++) {
        JsonObject b = boxes.add<JsonObject>();
        b["box"] = i;
        b["door_closed"] = _devMgr ? _devMgr->getLimitSwitchDriver().isClosed(i) : true;
        
        int lockAng = SERVO_LOCKED_ANGLE;
        int unlockAng = SERVO_UNLOCKED_ANGLE;
        if (_storageMgr) {
            _storageMgr->loadServoCalib(i, lockAng, unlockAng);
        }
        b["lock_angle"] = lockAng;
        b["unlock_angle"] = unlockAng;

        BoxPricingConfig cfg;
        if (_storageMgr) {
            _storageMgr->loadBoxPricingConfig(i, cfg);
        }
        b["size"] = cfg.size;
        b["dimensions"] = cfg.dimensions;
        b["base_price"] = cfg.basePrice;
        b["overdue_price_per_day"] = cfg.overduePricePerDay;
        b["max_overdue_days"] = cfg.maxOverdueDays;
    }

    JsonObject tech = doc["tech_door"].to<JsonObject>();
    tech["box"] = TECH_DOOR_INDEX;
    tech["door_closed"] = _devMgr ? _devMgr->getLimitSwitchDriver().isClosed(TECH_DOOR_INDEX) : true;

    String response;
    serializeJson(doc, response);
    _server.send(200, "application/json", response);
}

void WebServerService::handleWifiScan() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }

    int n = WiFi.scanNetworks();
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();

    if (n > 0) {
        for (int i = 0; i < n; ++i) {
            JsonObject item = arr.add<JsonObject>();
            item["ssid"] = WiFi.SSID(i);
            item["rssi"] = WiFi.RSSI(i);
            item["secure"] = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
        }
    }

    String response;
    serializeJson(doc, response);
    _server.send(200, "application/json", response);
}

void WebServerService::handleGetSavedWifi() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }

    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();

    if (_storageMgr) {
        auto list = _storageMgr->getSavedWifiList();
        for (const auto& item : list) {
            JsonObject obj = arr.add<JsonObject>();
            obj["ssid"] = item.ssid;
        }
    }

    String response;
    serializeJson(doc, response);
    _server.send(200, "application/json", response);
}

void WebServerService::handlePostConnectSaved() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }

    String ssid = "";

    if (_server.hasArg("plain")) {
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, _server.arg("plain"));
        if (!err && !doc["ssid"].isNull()) {
            ssid = doc["ssid"].as<String>();
        }
    } else if (_server.hasArg("ssid")) {
        ssid = _server.arg("ssid");
    }

    if (ssid.length() == 0 || !_netMgr || !_netMgr->connectSaved(ssid)) {
        _server.send(400, "application/json", "{\"success\":false,\"error\":\"Cannot connect to saved WiFi\"}");
        return;
    }

    _server.send(200, "application/json", "{\"success\":true,\"message\":\"Connecting to saved WiFi...\"}");
}

void WebServerService::handlePostDeleteSaved() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }

    String ssid = "";

    if (_server.hasArg("plain")) {
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, _server.arg("plain"));
        if (!err && !doc["ssid"].isNull()) {
            ssid = doc["ssid"].as<String>();
        }
    } else if (_server.hasArg("ssid")) {
        ssid = _server.arg("ssid");
    }

    if (ssid.length() == 0 || !_storageMgr || !_storageMgr->removeWifi(ssid.c_str())) {
        _server.send(400, "application/json", "{\"success\":false,\"error\":\"Cannot delete saved WiFi\"}");
        return;
    }

    _server.send(200, "application/json", "{\"success\":true,\"message\":\"Deleted saved WiFi\"}");
}

void WebServerService::handlePostWifi() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }

    String ssid = "";
    String password = "";

    if (_server.hasArg("plain")) {
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, _server.arg("plain"));
        if (!error) {
            ssid = doc["ssid"].as<String>();
            password = doc["password"].as<String>();
        }
    } else {
        if (_server.hasArg("ssid")) ssid = _server.arg("ssid");
        if (_server.hasArg("password")) password = _server.arg("password");
    }

    if (ssid.length() == 0) {
        _server.send(400, "application/json", "{\"success\":false,\"error\":\"SSID cannot be empty\"}");
        return;
    }

    if (_storageMgr) {
        _storageMgr->saveWiFiConfig(ssid.c_str(), password.c_str());
    }

    if (_netMgr) {
        _netMgr->connectWiFi(ssid, password);
    }

    _server.send(200, "application/json", "{\"success\":true,\"message\":\"WiFi config saved. Reconnecting...\"}");
}

void WebServerService::handleGetMqtt() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }

    JsonDocument doc;
    if (_mqttMgr) {
        doc["broker"] = _mqttMgr->getBroker();
        doc["port"] = _mqttMgr->getPort();
        doc["user"] = _mqttMgr->getUser();
        doc["pass"] = _mqttMgr->getPass();
        doc["device_id"] = _mqttMgr->getDeviceId();
        doc["connected"] = _mqttMgr->isConnected();
    } else {
        doc["broker"] = MQTT_BROKER;
        doc["port"] = MQTT_PORT;
        doc["user"] = MQTT_USER;
        doc["pass"] = MQTT_PASS;
        doc["device_id"] = DEVICE_ID;
        doc["connected"] = false;
    }
    String res;
    serializeJson(doc, res);
    _server.send(200, "application/json", res);
}

void WebServerService::handlePostMqtt() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }

    String body = _server.arg("plain");
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, body);
    if (err) {
        _server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    const char* broker = doc["broker"] | "";
    int port = doc["port"] | 1883;
    const char* user = doc["user"] | "";
    const char* pass = doc["pass"] | "";
    const char* devId = doc["device_id"] | "SB-001";

    if (strlen(broker) == 0) {
        _server.send(400, "application/json", "{\"error\":\"Broker khong duoc de trong!\"}");
        return;
    }

    if (_storageMgr) {
        _storageMgr->saveMqttConfig(broker, port, user, pass, devId);
    }
    if (_mqttMgr) {
        _mqttMgr->updateConfig(broker, port, user, pass, devId);
    }

    _server.send(200, "application/json", "{\"success\":true,\"message\":\"Da luu cau hinh va cap nhat ket noi MQTT!\"}");
}

void WebServerService::handlePostServoCalib() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }

    uint8_t box = 0;
    int lockAngle = SERVO_LOCKED_ANGLE;
    int unlockAngle = SERVO_UNLOCKED_ANGLE;
    String action = "save";

    if (_server.hasArg("plain")) {
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, _server.arg("plain"));
        if (!error) {
            box = doc["box"] | 0;
            lockAngle = doc["lock_angle"] | SERVO_LOCKED_ANGLE;
            unlockAngle = doc["unlock_angle"] | SERVO_UNLOCKED_ANGLE;
            if (!doc["action"].isNull()) {
                action = doc["action"].as<String>();
            }
        }
    } else {
        if (_server.hasArg("box")) box = _server.arg("box").toInt();
        if (_server.hasArg("lock_angle")) lockAngle = _server.arg("lock_angle").toInt();
        if (_server.hasArg("unlock_angle")) unlockAngle = _server.arg("unlock_angle").toInt();
        if (_server.hasArg("action")) action = _server.arg("action");
    }

    if (box >= TOTAL_BOXES) {
        _server.send(400, "application/json", "{\"success\":false,\"error\":\"Invalid box index\"}");
        return;
    }

    if (action == "test_unlock" && _devMgr) {
        _devMgr->getServoDriver().setAngle(box, unlockAngle);
    } else if (action == "test_lock" && _devMgr) {
        _devMgr->getServoDriver().setAngle(box, lockAngle);
    } else {
        // Mặc định lưu và đưa về góc khóa
        if (_storageMgr) {
            _storageMgr->saveServoCalib(box, lockAngle, unlockAngle);
        }
        if (_devMgr) {
            _devMgr->getServoDriver().setAngle(box, lockAngle);
        }
    }

    JsonDocument resDoc;
    resDoc["success"] = true;
    resDoc["box"] = box;
    resDoc["lock_angle"] = lockAngle;
    resDoc["unlock_angle"] = unlockAngle;
    resDoc["action"] = action;

    String response;
    serializeJson(resDoc, response);
    _server.send(200, "application/json", response);
}

void WebServerService::handlePostTechDoorOpen() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }

    if (_devMgr) {
        Serial.println(F("[WebServer] Kỹ thuật viên yêu cầu mở CỬA TỦ KỸ THUẬT (Kênh 4 / Servo 5)"));
        int lockAng = SERVO_LOCKED_ANGLE;
        int unlockAng = SERVO_UNLOCKED_ANGLE;
        if (_storageMgr) {
            _storageMgr->loadServoCalib(TECH_DOOR_INDEX, lockAng, unlockAng);
        }
        // Gạt mở chốt lẫy
        _devMgr->getServoDriver().setAngle(TECH_DOOR_INDEX, unlockAng);
        delay(400);
        // Trả servo về vị trí khóa để lẫy vật lý tự sập khi đóng cửa
        _devMgr->getServoDriver().setAngle(TECH_DOOR_INDEX, lockAng, false);
        _devMgr->getLimitSwitchDriver().assumeOpened(TECH_DOOR_INDEX);
        _devMgr->getBuzzerDriver().beep(150);
    }

    _server.send(200, "application/json", "{\"success\":true,\"message\":\"Đã mở chốt Cửa Tủ Kỹ Thuật thành công!\"}");
}

void WebServerService::handlePostTechRetrieveOpen() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"missing_body\"}");
        return;
    }
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"error\":\"invalid_json\"}");
        return;
    }
    int box = doc["box"] | -1;
    if (box < 0 || box >= 4 || !_devMgr) {
        _server.send(400, "application/json", "{\"error\":\"invalid_box\"}");
        return;
    }
    _devMgr->getServoDriver().unlock(box);
    delay(400);
    _devMgr->getServoDriver().lock(box, false);
    _devMgr->getLimitSwitchDriver().assumeOpened(box);
    _devMgr->getBuzzerDriver().beep(150);

    char msg[64];
    snprintf(msg, sizeof(msg), "Đã mở chốt ngăn %d để thu hồi!", box + 1);
    JsonDocument res;
    res["success"] = true;
    res["message"] = msg;
    String out;
    serializeJson(res, out);
    _server.send(200, "application/json", out);
}

void WebServerService::handlePostTechConfirmCleared() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"missing_body\"}");
        return;
    }
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"error\":\"invalid_json\"}");
        return;
    }
    int box = doc["box"] | -1;
    if (box < 0 || box >= 4 || !_devMgr) {
        _server.send(400, "application/json", "{\"error\":\"invalid_box\"}");
        return;
    }
    bool isClosed = _devMgr->getLimitSwitchDriver().isClosed(box);
    if (!isClosed) {
        _server.send(400, "application/json", "{\"success\":false,\"error\":\"Cửa ngăn tủ chưa đóng khít! Vui lòng đóng cửa trước khi xác nhận.\"}");
        return;
    }
    if (_mqttMgr) {
        char boxStr[8];
        snprintf(boxStr, sizeof(boxStr), "%d", box);
        _mqttMgr->publishKeypadAction("tech_clear_box", boxStr);
    }
    _devMgr->getBuzzerDriver().beep(200);

    char msg[64];
    snprintf(msg, sizeof(msg), "Đã giải phóng ngăn %d về trạng thái sẵn sàng!", box + 1);
    JsonDocument res;
    res["success"] = true;
    res["message"] = msg;
    String out;
    serializeJson(res, out);
    _server.send(200, "application/json", out);
}

void WebServerService::handlePostReboot() {
    if (!checkAuth()) {
        _server.send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        return;
    }

    _server.send(200, "application/json", "{\"success\":true,\"message\":\"Rebooting in 1s...\"}");
    _pendingReboot = true;
    _rebootTime = millis() + 1000;
}

void WebServerService::handleNotFound() {
    String host = _server.hostHeader();
    // Khi đang phát AP, nếu người dùng gõ bất kỳ tên miền nào (hoặc captive probe), tự chuyển về trang chủ
    if (_netMgr && _netMgr->isApMode() && !host.endsWith(".local") && !host.startsWith("192.168.")) {
        _server.sendHeader("Location", "http://192.168.4.1/", true);
        _server.send(302, "text/plain", "");
        return;
    }
    _server.send(404, "application/json", "{\"error\":\"Endpoint not found\"}");
}

void WebServerService::update() {
    _server.handleClient();

    if (_pendingReboot && millis() >= _rebootTime) {
        Serial.println(F("[WebServer] Thực hiện khởi động lại thiết bị theo yêu cầu..."));
        delay(100);
        ESP.restart();
    }
}
