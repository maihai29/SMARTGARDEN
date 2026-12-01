#include <Arduino.h>
#include <SPI.h>
#include <DHT.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#define DHT_PIN   4
#define DHT_TYPE  DHT22
#define SOIL_PIN  34
#define TFT_CS    5
#define TFT_DC    27   
#define TFT_RST   26
#define UART_RX   16
#define UART_TX   17

// Hieu chinh cam bien do am dat (doc gia tri ADC thuc te de thay so)
#define SOIL_DRY  3500   // ADC khi kho (ngoai khong khi)
#define SOIL_WET  1500   // ADC khi uot (nhung vao nuoc)

#define READ_INTERVAL_MS 2000   // DHT22 toi thieu 2 giay/lan

DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

float temp = NAN, hum = NAN;
int soilPct = 0;
bool fanOn = false, pumpOn = false, autoMode = true;
String rxBuf;
unsigned long lastRead = 0;

int readSoilPercent() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {          // trung binh 16 mau de loc nhieu
    sum += analogRead(SOIL_PIN);
    delay(2);
  }
  int raw = sum / 16;
  int pct = map(raw, SOIL_DRY, SOIL_WET, 0, 100);
  return constrain(pct, 0, 100);
}

void drawStatic() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(20, 4);
  tft.print("SMART GARDEN");
  tft.drawFastHLine(0, 16, 160, ST77XX_WHITE);
}

void drawValues() {
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);   // co nen de khong nhap nhay
  tft.setCursor(4, 24);  tft.printf("Nhiet do: %5.1f C ", temp);
  tft.setCursor(4, 40);  tft.printf("Do am KK: %5.1f %% ", hum);
  tft.setCursor(4, 56);  tft.printf("Do am dat:%4d %%  ", soilPct);
  tft.setCursor(4, 76);  tft.printf("Che do : %s  ", autoMode ? "TU DONG" : "THU CONG");
  tft.setTextColor(fanOn ? ST77XX_GREEN : ST77XX_RED, ST77XX_BLACK);
  tft.setCursor(4, 92);  tft.printf("Quat   : %s ", fanOn ? "BAT" : "TAT");
  tft.setTextColor(pumpOn ? ST77XX_GREEN : ST77XX_RED, ST77XX_BLACK);
  tft.setCursor(4, 108); tft.printf("Bom    : %s ", pumpOn ? "BAT" : "TAT");
}

void parseFromEsp2(const String &line) {
  int f, p, m;
  if (sscanf(line.c_str(), "F:%d,P:%d,M:%d", &f, &p, &m) == 3) {
    fanOn = f; pumpOn = p; autoMode = m;
  }
}

void handleUart() {
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '\n') {
      rxBuf.trim();
      if (rxBuf.length()) parseFromEsp2(rxBuf);
      rxBuf = "";
    } else if (rxBuf.length() < 64) {
      rxBuf += c;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, UART_RX, UART_TX);
  analogReadResolution(12);
  dht.begin();
  tft.initR(INITR_BLACKTAB);     // doi thanh GREENTAB/REDTAB neu mau/lech hinh
  tft.setRotation(1);
  drawStatic();
}

void loop() {
  handleUart();

  if (millis() - lastRead >= READ_INTERVAL_MS) {
    lastRead = millis();
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) { temp = t; hum = h; }
    else Serial.println("Loi doc DHT22");
    soilPct = readSoilPercent();

    if (!isnan(temp)) {
      Serial2.printf("T:%.1f,H:%.1f,S:%d\n", temp, hum, soilPct);
    }
    Serial.printf("T=%.1f H=%.1f S=%d%%\n", temp, hum, soilPct);
    drawValues();
  }
}