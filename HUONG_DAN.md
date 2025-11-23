# 🚀 HƯỚNG DẪN CÀI ĐẶT VÀ CHẠY HỆ THỐNG

## 📋 YÊU CẦU:

### Phần cứng:
- ESP8266 NodeMCU
- LED Matrix MAX7219 (4 modules)
- Dây kết nối

### Phần mềm:
- Node.js (đã cài)
- Arduino IDE
- Thư viện ESP8266:
  - ESP8266WiFi
  - WebSocketsClient (cần cài thêm)
  - ArduinoJson
  - MD_Parola
  - MD_MAX72XX

---

## 🔧 BƯỚC 1: CÀI ĐẶT THƯ VIỆN CHO ESP8266

### 1.1. Mở Arduino IDE

### 1.2. Cài thư viện WebSocketsClient:
```
Tools → Manage Libraries → Tìm "WebSocketsClient" → Install
(Tác giả: Markus Sattler)
```

### 1.3. Kiểm tra các thư viện khác đã cài:
- ArduinoJson ✅ (đã có)
- MD_Parola ✅ (đã có)
- MD_MAX72XX ✅ (đã có)

---

## 🌐 BƯỚC 2: CẤU HÌNH IP MÁY TÍNH

### 2.1. Kiểm tra IP máy tính:

**Windows:**
```bash
ipconfig
```
Tìm dòng: `IPv4 Address. . . . . . . . . . . : 192.168.1.XXX`

**Mac/Linux:**
```bash
ifconfig
```

### 2.2. Cập nhật IP trong code ESP8266:

Mở file: `esp8266/esp8266_websocket.ino`

Dòng 14, đổi thành IP máy tính của bạn:
```cpp
const char* ws_host = "192.168.1.100";  // ĐỔI THÀNH IP CỦA BẠN!
```

Ví dụ: Nếu IP máy bạn là `192.168.1.105`, đổi thành:
```cpp
const char* ws_host = "192.168.1.105";
```

---

## 🚀 BƯỚC 3: CHẠY SERVER NODE.JS

### 3.1. Mở Terminal/CMD tại thư mục `server/`

### 3.2. Cài dependencies (nếu chưa):
```bash
npm install
```

### 3.3. Chạy server:
```bash
node server.js
```

### 3.4. Kiểm tra output:
```
🚀 Server running on http://localhost:4242
📡 WebSocket server running on ws://localhost:4242
🌐 Open http://localhost:4242 in your browser
```

✅ **Server đã chạy!**

---

## 📱 BƯỚC 4: UPLOAD CODE LÊN ESP8266

### 4.1. Mở file `esp8266/esp8266_websocket.ino` trong Arduino IDE

### 4.2. Chọn board:
```
Tools → Board → ESP8266 Boards → NodeMCU 1.0 (ESP-12E Module)
```

### 4.3. Chọn Port:
```
Tools → Port → COM3 (hoặc COM khác)
```

### 4.4. Upload:
```
Sketch → Upload (hoặc Ctrl+U)
```

### 4.5. Mở Serial Monitor (Ctrl+Shift+M):
```
Baud rate: 115200
```

### 4.6. Kiểm tra output:
```
====== ESP8266 LED Matrix ======
Dang ket noi WiFi.....
✅ WiFi ket noi thanh cong!
IP: 192.168.1.123
📡 Dang ket noi WebSocket...
✅ WebSocket ket noi thanh cong!
```

✅ **ESP8266 đã kết nối!**

---

## 🌐 BƯỚC 5: MỞ GIAO DIỆN WEB

### 5.1. Mở trình duyệt

### 5.2. Truy cập:
```
http://localhost:4242
```

### 5.3. Kiểm tra status:
- Nếu thấy: **"Đã kết nối"** với chấm xanh → ✅ OK
- Nếu thấy: **"Mất kết nối"** → ❌ Kiểm tra lại server

---

## 🎮 BƯỚC 6: ĐIỀU KHIỂN LED MATRIX

### 6.1. Thử các nút:
- **⏰ Hiển thị Giờ** → LED hiển thị giờ
- **📅 Hiển thị Ngày** → LED hiển thị ngày
- **🌤️ Thời tiết** → LED hiển thị thời tiết
- **💱 Tỷ giá VND** → LED hiển thị tỷ giá
- **💶 Tỷ giá EUR** → LED hiển thị EUR
- **🔄 Hiển thị Tất cả** → LED hiển thị tuần tự

### 6.2. Thử nội dung tùy chỉnh:
1. Nhập text vào ô input
2. Click **📤 Gửi**
3. LED hiển thị text của bạn!

---

## 🔍 KIỂM TRA KẾT NỐI

### Trên Terminal (Server):
```
✅ ESP8266 connected!
📨 Command from web: { mode: 'time' }
✅ Command sent to ESP8266
```

### Trên Serial Monitor (ESP8266):
```
📨 Nhan tin nhan: {"type":"display","mode":"time"}
🎯 Che do: time
```

### Trên Web Browser:
```
✅ Lệnh đã gửi thành công!
```

---

## ❌ XỬ LÝ LỖI

### Lỗi 1: ESP8266 không kết nối WebSocket
**Nguyên nhân:** IP sai hoặc server chưa chạy

**Giải pháp:**
1. Kiểm tra IP máy tính: `ipconfig`
2. Cập nhật IP trong code ESP8266
3. Đảm bảo server đang chạy
4. Đảm bảo cùng mạng WiFi

### Lỗi 2: Web không kết nối được
**Nguyên nhân:** Server chưa chạy

**Giải pháp:**
```bash
cd server
node server.js
```

### Lỗi 3: LED không hiển thị
**Nguyên nhân:** Kết nối phần cứng sai

**Giải pháp:**
Kiểm tra kết nối:
```
ESP8266  →  MAX7219
D5 (CLK) →  CLK
D7 (DIN) →  DIN
D8 (CS)  →  CS
VCC      →  5V
GND      →  GND
```

---

## 📊 KIẾN TRÚC HỆ THỐNG

```
┌─────────────┐
│ Web Browser │ (http://localhost:4242)
└──────┬──────┘
       │ WebSocket
       ↓
┌─────────────┐
│ Node.js     │ (Port 4242)
│ Server      │ + SQLite Database
└──────┬──────┘
       │ WebSocket
       ↓
┌─────────────┐
│ ESP8266     │ (192.168.1.XXX)
│ NodeMCU     │
└──────┬──────┘
       │ SPI
       ↓
┌─────────────┐
│ LED Matrix  │ (MAX7219)
│ 4 modules   │
└─────────────┘
```

---

## 🎯 DEMO FLOW

1. **Mở web** → http://localhost:4242
2. **Click nút "⏰ Hiển thị Giờ"**
3. **Web → WebSocket → Server**
4. **Server → WebSocket → ESP8266**
5. **ESP8266 → SPI → LED Matrix**
6. **LED hiển thị giờ!** ✅

---

## 📝 GHI CHÚ

- Server phải chạy trước khi ESP8266 kết nối
- ESP8266 tự động reconnect nếu mất kết nối
- Database lưu tại: `server/iot.db`
- Logs được lưu tự động

---

## 🎓 CHO BÀI TẬP

Khi nộp bài, chạy:
```bash
cd server
node server.js
```

Sau đó demo:
1. Mở web: http://localhost:4242
2. Click các nút điều khiển
3. LED hiển thị theo lệnh
4. Xem logs trong database

✅ **HOÀN THÀNH!**
