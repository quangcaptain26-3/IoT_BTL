
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>

#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>

// Thông tin WiFi
const char* ssid = "PhamMinhQuang";
const char* password = "26032004";

// Định nghĩa chân LED
const int NodeMcuLed = 16; //D0
const int EspLed = 2; //D4

// Cấu hình phần cứng LED Matrix
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4

#define CLK_PIN   D5 // hoặc SCK
#define DATA_PIN  D7 // hoặc MOSI
#define CS_PIN    D8 // hoặc SS

// Tốc độ cuộn chữ
uint8_t scrollSpeed = 30; 
uint16_t scrollPause = 2000; // tính bằng mili giây

// Thông điệp mặc định
#define  BUF_SIZE  75
char curMessage[BUF_SIZE] = { "Chao mung den Viet Nam!" };

// Kết nối SPI phần cứng
MD_Parola P = MD_Parola(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);
MD_MAX72XX mx = MD_MAX72XX(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);
#define  DELAYTIME  25  // tính bằng mili giây


void setup(void)
{
  mx.begin();
  Serial.begin(57600);
  
  WiFi.begin(ssid, password);
  delay(300);
  Serial.println("----Khoi dong----");
  Serial.println(WiFi.status());
   
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print("Dang ket noi...");
  }
  
  pinMode(NodeMcuLed, OUTPUT);
  pinMode(EspLed, OUTPUT);
  
  Serial.println("\nKet noi WiFi thanh cong!");
  Serial.print("Dia chi IP: ");
  Serial.println(WiFi.localIP());
}

void loop(void)
{
  // Biến lưu trữ dữ liệu
  String YY = "", MM = "", DD = "";
  String timeHH = "", timeMM = "", timeSS = "";
  int dayWeek = 1;
  float temperature = 0;
  float windSpeed = 0;
  String weatherDesc = "";

//==================================================================
//  PHẦN 1: LẤY THỜI GIAN TỪ OPEN-METEO API
//==================================================================

  Serial.println("\n========== LAY THOI GIAN ==========");
  String timeApiUrl = "http://api.open-meteo.com/v1/forecast?latitude=21.0285&longitude=105.8542&current_weather=true&timezone=Asia/Bangkok&forecast_days=1";
  JsonDocument timeDoc = API_Request_Get(timeApiUrl);
  
  if(!timeDoc.isNull() && timeDoc.containsKey("current_weather")){
    JsonObject current = timeDoc["current_weather"];
    String currentTime = current["time"].as<const char*>();  // Format: "2025-11-23T15:54"
    
    if(currentTime.length() > 0){
      YY = currentTime.substring(0, 4);
      MM = currentTime.substring(5, 7);
      DD = currentTime.substring(8, 10);
      timeHH = currentTime.substring(11, 13);
      timeMM = currentTime.substring(14, 16);
      timeSS = "00";
      
      Serial.println("Ngay: " + DD + "/" + MM + "/" + YY);
      Serial.println("Gio: " + timeHH + ":" + timeMM + ":" + timeSS);
    }
  } else {
    Serial.println("LOI: Khong lay duoc thoi gian!");
    YY = "2025"; MM = "01"; DD = "01";
    timeHH = "00"; timeMM = "00"; timeSS = "00";
  }

//==================================================================
//  PHẦN 2: HIỂN THỊ GIỜ TRÊN LED MATRIX
//==================================================================

  cross();
  P.begin();
  for(int x=1; x<=2; x++){
    if(timeHH.indexOf("1") > -1)
      P.print("  "+timeHH + ":" + timeMM);
    else
      P.print(" "+timeHH + ":" + timeMM);
    delay(1000);
    if(timeHH.indexOf("1") > -1)
      P.print("  "+timeHH + " " + timeMM);
    else
      P.print(" "+timeHH + " " + timeMM);
    delay(1000);
  }

  stripe();

//==================================================================
//  PHẦN 3: HIỂN THỊ NGÀY THÁNG NĂM TRÊN LED MATRIX
//==================================================================

  // Chuyển đổi tháng sang tiếng Việt
  String sMM = ""; 
  if(MM == "01") sMM = "Thang Mot";
  else if(MM == "02") sMM = "Thang Hai";
  else if(MM == "03") sMM = "Thang Ba";
  else if(MM == "04") sMM = "Thang Tu";
  else if(MM == "05") sMM = "Thang Nam";
  else if(MM == "06") sMM = "Thang Sau";
  else if(MM == "07") sMM = "Thang Bay";
  else if(MM == "08") sMM = "Thang Tam";
  else if(MM == "09") sMM = "Thang Chin";
  else if(MM == "10") sMM = "Thang Muoi";
  else if(MM == "11") sMM = "Thang Muoi Mot";
  else if(MM == "12") sMM = "Thang Muoi Hai";

  // Tính ngày trong tuần bằng thuật toán Zeller's congruence
  int year = YY.toInt();
  int month = MM.toInt();
  int day = DD.toInt();
  
  // Điều chỉnh cho thuật toán Zeller (tháng 1,2 -> tháng 13,14 của năm trước)
  if(month < 3) {
    month += 12;
    year -= 1;
  }
  
  int q = day;
  int m = month;
  int k = year % 100;  // Năm trong thế kỷ
  int j = year / 100;  // Thế kỷ
  
  // Công thức Zeller
  int h = (q + ((13 * (m + 1)) / 5) + k + (k / 4) + (j / 4) - (2 * j)) % 7;
  
  // Chuyển đổi kết quả Zeller (0=Sat, 1=Sun, 2=Mon...) sang ISO (1=Mon, 7=Sun)
  int isoDay = ((h + 5) % 7) + 1;
  
  String sDayWeek = ""; 
  if(isoDay == 1) sDayWeek = "Thu Hai";
  else if(isoDay == 2) sDayWeek = "Thu Ba";
  else if(isoDay == 3) sDayWeek = "Thu Tu";
  else if(isoDay == 4) sDayWeek = "Thu Nam";
  else if(isoDay == 5) sDayWeek = "Thu Sau";
  else if(isoDay == 6) sDayWeek = "Thu Bay";
  else if(isoDay == 7) sDayWeek = "Chu Nhat";
  
  Serial.println("Thu trong tuan: " + sDayWeek + " (ISO day: " + String(isoDay) + ")");
  
  String dateText = sDayWeek + ", " + sMM + " " + DD + ", " + YY + "           ";
  scrollText(dateText.c_str());
  stripe();

//==================================================================
//  PHẦN 4: LẤY THỜI TIẾT TỪ OPEN-METEO API (ĐANG COMMENT)
//==================================================================

  /*
  Serial.println("\n========== LAY THOI TIET ==========");
  String weatherApiUrl = "http://api.open-meteo.com/v1/forecast?latitude=21.0285&longitude=105.8542&current_weather=true&timezone=Asia/Bangkok";
  JsonDocument weatherDoc = API_Request_Get(weatherApiUrl);
  
  if(!weatherDoc.isNull() && weatherDoc.containsKey("current_weather")){
    JsonObject current = weatherDoc["current_weather"];
    
    temperature = current["temperature"].as<float>();
    windSpeed = current["windspeed"].as<float>();
    int weatherCode = current["weathercode"].as<int>();
    
    // Chuyển đổi weather code sang mô tả tiếng Việt
    if(weatherCode == 0) weatherDesc = "Troi quang";
    else if(weatherCode <= 3) weatherDesc = "Co may";
    else if(weatherCode <= 48) weatherDesc = "Co suong mu";
    else if(weatherCode <= 67) weatherDesc = "Co mua";
    else if(weatherCode <= 77) weatherDesc = "Co tuyet";
    else if(weatherCode <= 82) weatherDesc = "Mua to";
    else if(weatherCode <= 86) weatherDesc = "Mua tuyet";
    else weatherDesc = "Co bao";
    
    Serial.println("Nhiet do: " + String(temperature) + "C");
    Serial.println("Mo ta: " + weatherDesc);
    Serial.println("Gio: " + String(windSpeed) + " km/h");
    
    String weatherText = "Thoi tiet Ha Noi: " + String((int)temperature) + "C, " + weatherDesc + ", Gio: " + String((int)windSpeed) + " km/h           ";
    scrollText(weatherText.c_str());
    stripe();
  } else {
    Serial.println("LOI: Khong lay duoc thoi tiet!");
    String weatherText = "Thoi tiet: Khong co du lieu           ";
    scrollText(weatherText.c_str());
    stripe();
  }
  */

//==================================================================
//  PHẦN 5: LẤY TỶ GIÁ USD SANG CÁC ĐỒNG TIỀN KHÁC
//==================================================================

  Serial.println("\n========== LAY TY GIA ==========");
  // Sử dụng ExchangeRate-API v6 với API key
  // API trả về tỷ giá của USD so với các đồng tiền khác
  
  String exchangeApiUrl = "https://v6.exchangerate-api.com/v6/2cfe3612dbb2777408b8ffe1/latest/USD";
  JsonDocument exchangeDoc = API_Request_Get(exchangeApiUrl);
  
  if(!exchangeDoc.isNull() && exchangeDoc.containsKey("conversion_rates")){
    JsonObject rates = exchangeDoc["conversion_rates"];
    
    // Lấy tỷ giá các đồng tiền phổ biến
    float vndRate = rates["VND"].as<float>();
    float eurRate = rates["EUR"].as<float>();
    float gbpRate = rates["GBP"].as<float>();
    float jpyRate = rates["JPY"].as<float>();
    float cnyRate = rates["CNY"].as<float>();
    float audRate = rates["AUD"].as<float>();
    
    Serial.println("Ty gia USD:");
    Serial.println("  - VND: " + String((int)vndRate));
    Serial.println("  - EUR: " + String(eurRate, 4));
    Serial.println("  - GBP: " + String(gbpRate, 4));
    Serial.println("  - JPY: " + String(jpyRate, 2));
    Serial.println("  - CNY: " + String(cnyRate, 4));
    Serial.println("  - AUD: " + String(audRate, 4));
    
    // Hiển thị lần lượt từng loại tiền
    String exchangeText = "";
    
    // 1. VND
    exchangeText = "1 USD = " + String((int)vndRate) + " VND           ";
    scrollText(exchangeText.c_str());
    stripe();
    
    // 2. EUR
    exchangeText = "1 USD = " + String(eurRate, 4) + " EUR           ";
    scrollText(exchangeText.c_str());
    stripe();
    
    // 3. GBP
    exchangeText = "1 USD = " + String(gbpRate, 4) + " GBP           ";
    scrollText(exchangeText.c_str());
    stripe();
    
    // 4. JPY
    exchangeText = "1 USD = " + String((int)jpyRate) + " JPY           ";
    scrollText(exchangeText.c_str());
    stripe();
    
    // 5. CNY (Yuan Trung Quốc)
    exchangeText = "1 USD = " + String(cnyRate, 4) + " CNY           ";
    scrollText(exchangeText.c_str());
    stripe();
    
    // 6. AUD
    exchangeText = "1 USD = " + String(audRate, 4) + " AUD           ";
    scrollText(exchangeText.c_str());
    stripe();
    
  } else {
    Serial.println("LOI: Khong lay duoc ty gia!");
    String exchangeText = "Ty gia: Khong co du lieu           ";
    scrollText(exchangeText.c_str());
    stripe();
  }

  Serial.println("\n========================================");
  Serial.println("Hoan thanh 1 vong lap!");
  Serial.println("========================================\n");
  
  delay(5000); // Chờ 5 giây trước khi lặp lại
}

//==================================================================
//  HÀM LẤY DỮ LIỆU TỪ API
//==================================================================

JsonDocument API_Request_Get(String link){
  HTTPClient http;

  Serial.println("Dang goi API: " + link);
  
  // Kiểm tra xem là HTTP hay HTTPS
  if(link.startsWith("https://")){
    // Sử dụng WiFiClientSecure cho HTTPS
    WiFiClientSecure client;
    client.setInsecure(); // Bỏ qua xác thực SSL
    
    http.begin(client, link);
    http.setTimeout(10000); // Timeout 10 giây
    int httpCode = http.GET();
     
    JsonDocument doc;
    
    if (httpCode > 0) {
      if(httpCode == HTTP_CODE_OK){
        String payload = http.getString();
        Serial.println("Nhan duoc du lieu (kich thuoc: " + String(payload.length()) + " bytes)");
        
        DeserializationError error = deserializeJson(doc, payload);

        if(error){
          Serial.println("LOI phan tich JSON: " + String(error.c_str()));
        } else {
          Serial.println("Phan tich JSON thanh cong!");
        }
      } else {
        Serial.println("LOI HTTP code: " + String(httpCode));
      }
    } else {
      Serial.println("LOI ket noi API!");
    }
    
    http.end();
    return doc;
    
  } else {
    // Sử dụng WiFiClient cho HTTP
    WiFiClient client;
    
    http.begin(client, link);
    http.setTimeout(10000); // Timeout 10 giây
    int httpCode = http.GET();
     
    JsonDocument doc;
    
    if (httpCode > 0) {
      if(httpCode == HTTP_CODE_OK){
        String payload = http.getString();
        Serial.println("Nhan duoc du lieu (kich thuoc: " + String(payload.length()) + " bytes)");
        
        DeserializationError error = deserializeJson(doc, payload);

        if(error){
          Serial.println("LOI phan tich JSON: " + String(error.c_str()));
        } else {
          Serial.println("Phan tich JSON thanh cong!");
        }
      } else {
        Serial.println("LOI HTTP code: " + String(httpCode));
      }
    } else {
      Serial.println("LOI ket noi API!");
    }
    
    http.end();
    return doc;
  }
}

//==================================================================
//  CÁC HÀM HIỂN THỊ LED MATRIX
//==================================================================

void scrollText(const char *p)
{
  uint8_t charWidth;
  uint8_t cBuf[8];

  mx.clear();

  while (*p != '\0')
  {
    charWidth = mx.getChar(*p++, sizeof(cBuf) / sizeof(cBuf[0]), cBuf);

    for (uint8_t i=0; i<=charWidth; i++)
    {
      mx.transform(MD_MAX72XX::TSL);
      if (i < charWidth)
        mx.setColumn(0, cBuf[i]);
      delay(DELAYTIME);
    }
  }
}

void stripe()
{
  const uint16_t maxCol = MAX_DEVICES*ROW_SIZE;
  const uint8_t  stripeWidth = 10;

  mx.clear();

  for (uint16_t col=0; col<maxCol + ROW_SIZE + stripeWidth; col++)
  {
    for (uint8_t row=0; row < ROW_SIZE; row++)
    {
      mx.setPoint(row, col-row, true);
      mx.setPoint(row, col-row - stripeWidth, false);
    }
    delay(DELAYTIME);
  }
}

void cross()
{
  mx.clear();
  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);

  // Chéo xuống màn hình từ phải sang trái
  for (uint8_t i=0; i<ROW_SIZE; i++)
  {
    for (uint8_t j=0; j<MAX_DEVICES; j++)
    {
      mx.setColumn(j, i, 0xff);
      mx.setRow(j, i, 0xff);
    }
    mx.update();
    delay(DELAYTIME);
    for (uint8_t j=0; j<MAX_DEVICES; j++)
    {
      mx.setColumn(j, i, 0x00);
      mx.setRow(j, i, 0x00);
    }
  }

  // Di chuyển lên màn hình bên phải
  for (int8_t i=ROW_SIZE-1; i>=0; i--)
  {
    for (uint8_t j=0; j<MAX_DEVICES; j++)
    {
      mx.setColumn(j, i, 0xff);
      mx.setRow(j, ROW_SIZE-1, 0xff);
    }
    mx.update();
    delay(DELAYTIME);
    for (uint8_t j=0; j<MAX_DEVICES; j++)
    {
      mx.setColumn(j, i, 0x00);
      mx.setRow(j, ROW_SIZE-1, 0x00);
    }
  }

  // Chéo lên màn hình từ trái sang phải
  for (uint8_t i=0; i<ROW_SIZE; i++)
  {
    for (uint8_t j=0; j<MAX_DEVICES; j++)
    {
      mx.setColumn(j, i, 0xff);
      mx.setRow(j, ROW_SIZE-1-i, 0xff);
    }
    mx.update();
    delay(DELAYTIME);
    for (uint8_t j=0; j<MAX_DEVICES; j++)
    {
      mx.setColumn(j, i, 0x00);
      mx.setRow(j, ROW_SIZE-1-i, 0x00);
    }
  }
  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
}
