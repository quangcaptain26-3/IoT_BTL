#include <ESP8266WiFi.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>

#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>

// Thông tin WiFi
const char* ssid = "PhamMinhQuang";
const char* password = "26032004";

// Thông tin WebSocket Server
const char* ws_host = "192.168.1.5";  // Thử IP này trước
const int ws_port = 4242;

// Cấu hình phần cứng LED Matrix
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4

#define CLK_PIN   D5
#define DATA_PIN  D7
#define CS_PIN    D8

#define DELAYTIME  25

MD_Parola P = MD_Parola(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);
MD_MAX72XX mx = MD_MAX72XX(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);

// WebSocket client
WebSocketsClient webSocket;

// Biến lưu trữ dữ liệu hiển thị
String currentMode = "all";
String displayContent = "";
unsigned long lastDisplayChange = 0;
int allModeIndex = 0;

// Cache dữ liệu từ server
String cachedTime = "00:00";
String cachedDate = "01/01/2025";
String cachedWeather = "Ha Noi: 25C";
String cachedVND = "1 USD = 25350 VND";
String cachedEUR = "1 USD = 0.92 EUR";
String cachedGBP = "1 USD = 0.79 GBP";
String cachedJPY = "1 USD = 150 JPY";
String cachedCNY = "1 USD = 7.24 CNY";
String cachedAUD = "1 USD = 1.55 AUD";

void setup() {
  mx.begin();
  Serial.begin(57600);
  Serial.println("\n\n====== ESP8266 LED Matrix ======");
  
  // Kết nối WiFi
  WiFi.begin(ssid, password);
  Serial.print("Dang ket noi WiFi");
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\n✅ WiFi ket noi thanh cong!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  
  // Kết nối WebSocket
  Serial.println("📡 Dang ket noi WebSocket...");
  Serial.print("Server: ");
  Serial.print(ws_host);
  Serial.print(":");
  Serial.println(ws_port);
  
  webSocket.begin(ws_host, ws_port, "/");
  webSocket.onEvent(webSocketEvent);
  webSocket.setReconnectInterval(5000);
  
  // Hiển thị thông báo khởi động
  P.begin();
  P.print("READY");
  delay(2000);
}

void loop() {
  webSocket.loop();
  
  // Hiển thị theo mode hiện tại
  if (currentMode == "all") {
    displayAllMode();
  } else {
    displaySingleMode();
  }
  
  delay(10);
}

void webSocketEvent(WStype_t type, uint8_t * payload, size_t length) {
  switch(type) {
    case WStype_DISCONNECTED:
    {
      Serial.println("❌ WebSocket ngat ket noi");
      P.begin();
      P.print("OFFLINE");
      break;
    }
      
    case WStype_CONNECTED:
    {
      Serial.println("✅ WebSocket ket noi thanh cong!");
      
      // Gửi hello message
      JsonDocument doc;
      doc["type"] = "esp_hello";
      doc["device"] = "ESP8266_LED_Matrix";
      doc["ip"] = WiFi.localIP().toString();
      
      String output;
      serializeJson(doc, output);
      webSocket.sendTXT(output);
      
      P.begin();
      P.print("ONLINE");
      delay(1000);
      break;
    }
      
    case WStype_TEXT:
    {
      Serial.printf("📨 Nhan tin nhan: %s\n", payload);
      handleCommand((char*)payload);
      break;
    }
  }
}

void handleCommand(char* payload) {
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, payload);
  
  if (error) {
    Serial.println("❌ Loi phan tich JSON");
    return;
  }
  
  String type = doc["type"].as<String>();
  
  if (type == "display") {
    String mode = doc["mode"].as<String>();
    String content = doc["content"].as<String>();
    
    Serial.println("🎯 Mode: " + mode);
    Serial.println("📝 Content: " + content);
    
    currentMode = mode;
    displayContent = content;
    
    // Lưu vào cache tương ứng
    if (mode == "time") {
      cachedTime = content;
    } else if (mode == "date") {
      cachedDate = content;
    } else if (mode == "weather") {
      cachedWeather = content;
    } else if (mode == "vnd") {
      cachedVND = content;
    } else if (mode == "eur") {
      cachedEUR = content;
    } else if (mode == "gbp") {
      cachedGBP = content;
    } else if (mode == "jpy") {
      cachedJPY = content;
    } else if (mode == "cny") {
      cachedCNY = content;
    } else if (mode == "aud") {
      cachedAUD = content;
    }
    
    // Hiển thị ngay lập tức
    if (mode != "all") {
      displayNow(content);
    } else {
      allModeIndex = 0;
      lastDisplayChange = 0;
    }
  }
}

void displayNow(String content) {
  P.begin();
  
  // Nếu content ngắn (như giờ), dùng print
  if (content.length() <= 6) {
    // Thêm khoảng trắng để căn giữa
    String padded = " " + content;
    P.print(padded.c_str());
  } else {
    // Nếu content dài, dùng scroll
    scrollText(content.c_str());
  }
}

void displaySingleMode() {
  // Chỉ hiển thị một lần, không lặp lại
  // (đã hiển thị trong displayNow)
}

void displayAllMode() {
  // Hiển thị tuần tự: Time → Date → Weather → VND → EUR → GBP → JPY → CNY → AUD
  unsigned long now = millis();
  
  if (now - lastDisplayChange > 5000) {  // Đổi mỗi 5 giây
    lastDisplayChange = now;
    
    String content;
    switch(allModeIndex) {
      case 0: content = cachedTime; break;
      case 1: content = cachedDate; break;
      case 2: content = cachedWeather; break;
      case 3: content = cachedVND; break;
      case 4: content = cachedEUR; break;
      case 5: content = cachedGBP; break;
      case 6: content = cachedJPY; break;
      case 7: content = cachedCNY; break;
      case 8: content = cachedAUD; break;
    }
    
    Serial.println("🔄 All mode [" + String(allModeIndex) + "]: " + content);
    displayNow(content);
    
    allModeIndex = (allModeIndex + 1) % 9;  // 9 items total
  }
}

void scrollText(const char *p) {
  uint8_t charWidth;
  uint8_t cBuf[8];

  mx.clear();

  while (*p != '\0') {
    charWidth = mx.getChar(*p++, sizeof(cBuf) / sizeof(cBuf[0]), cBuf);

    for (uint8_t i=0; i<=charWidth; i++) {
      mx.transform(MD_MAX72XX::TSL);
      if (i < charWidth)
        mx.setColumn(0, cBuf[i]);
      delay(DELAYTIME);
    }
  }
}
