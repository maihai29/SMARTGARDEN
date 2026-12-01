#define BLYNK_TEMPLATE_ID   "TMPLxxxxxxx"
#define BLYNK_TEMPLATE_NAME "Smart Garden"
#define BLYNK_AUTH_TOKEN    "YOUR_AUTH_TOKEN"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

const char *WIFI_SSID = "Mai Hai";
const char *WIFI_PASS = "29071710";

#define RELAY_FAN   25   // signal_1
#define RELAY_PUMP  26   // signal_2
#define UART_RX     16
#define UART_TX     17

#define TEMP_HYST   1.0f      // vung tre quat (do C)
#define SOIL_HYST   5         // vung tre bom (%)
#define DATA_TIMEOUT_MS 6000  // mat du lieu tu ESP1 -> tat tai (an toan)

BlynkTimer timer;

float temp = 0, hum = 0;
int soilPct = 0;
bool fanOn = false, pumpOn = false, autoMode = true;
float tempTh = 32.0f;   // bat quat khi nhiet do > nguong
int soilTh = 40;        // bat bom khi do am dat < nguong
unsigned long lastRx = 0;
String rxBuf;

void setFan(bool on)  { fanOn = on;  digitalWrite(RELAY_FAN, on); }
void setPump(bool on) { pumpOn = on; digitalWrite(RELAY_PUMP, on); }

void runAuto() {
  if (!autoMode) return;
  if (millis() - lastRx > DATA_TIMEOUT_MS) {   // fail-safe
    setFan(false); setPump(false);
    return;
  }
  // Quat: bat khi vuot nguong, tat khi thap hon (nguong - hyst)
  if (temp > tempTh) setFan(true);
  else if (temp < tempTh - TEMP_HYST) setFan(false);
  // Bom: bat khi dat kho, tat khi du am (nguong + hyst)
  if (soilPct < soilTh) setPump(true);
  else if (soilPct > soilTh + SOIL_HYST) setPump(false);
}

void parseFromEsp1(const String &line) {
  float t, h; int s;
  if (sscanf(line.c_str(), "T:%f,H:%f,S:%d", &t, &h, &s) == 3) {
    temp = t; hum = h; soilPct = s;
    lastRx = millis();
    runAuto();
  }
}

void handleUart() {
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '\n') {
      rxBuf.trim();
      if (rxBuf.length()) parseFromEsp1(rxBuf);
      rxBuf = "";
    } else if (rxBuf.length() < 64) {
      rxBuf += c;
    }
  }
}

// Gui du lieu len Blynk + trang thai ve ESP1 de hien thi TFT
void publishData() {
  if (Blynk.connected()) {
    Blynk.virtualWrite(V0, temp);
    Blynk.virtualWrite(V1, hum);
    Blynk.virtualWrite(V2, soilPct);
    Blynk.virtualWrite(V3, fanOn);
    Blynk.virtualWrite(V4, pumpOn);
  }
  Serial2.printf("F:%d,P:%d,M:%d\n", fanOn, pumpOn, autoMode);
}

BLYNK_CONNECTED() { Blynk.syncVirtual(V5, V6, V7); }

BLYNK_WRITE(V3) { if (!autoMode) setFan(param.asInt()); }
BLYNK_WRITE(V4) { if (!autoMode) setPump(param.asInt()); }
BLYNK_WRITE(V5) { autoMode = param.asInt(); runAuto(); }
BLYNK_WRITE(V6) { tempTh = param.asFloat(); }
BLYNK_WRITE(V7) { soilTh = param.asInt(); }

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, UART_RX, UART_TX);
  pinMode(RELAY_FAN, OUTPUT);  digitalWrite(RELAY_FAN, LOW);
  pinMode(RELAY_PUMP, OUTPUT); digitalWrite(RELAY_PUMP, LOW);

  Blynk.begin(BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASS);
  timer.setInterval(2000L, publishData);
  timer.setInterval(1000L, runAuto);   // kiem tra timeout moi giay
}

void loop() {
  Blynk.run();
  timer.run();
  handleUart();
}