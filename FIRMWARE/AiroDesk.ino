// AiroDesk: XIAO ESP32-C3 + 0.96" I2C OLED + ENS160/AHT21
// Libraries: Adafruit SSD1306, Adafruit GFX, Adafruit AHTX0
#include <WiFi.h>
#include <Wire.h>
#include <time.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_AHTX0.h>

const char* WIFI_NAME = "YOUR_WIFI_NAME";      // 2.4 GHz only
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
const char* TIME_ZONE = "IST-5:30";

const int BUTTON = D1;
const int BATTERY = D2;

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Adafruit_AHTX0 aht;

uint8_t ensAddr = 0;          // 0 = sensor not found
bool ahtOK = false, screenOn = true, wifiOn = false;
float tempC = 0, humidity = 0;
int aqi = 0, tvoc = 0, eco2 = 0, ensState = 3, page = 0;
unsigned long lastRead = 0, wifiStart = 0, lastSync = 0;

// ---------- ENS160 (direct I2C, no library needed) ----------
void ensWrite(uint8_t reg, const uint8_t* data, int n) {
  Wire.beginTransmission(ensAddr);
  Wire.write(reg);
  Wire.write(data, n);
  Wire.endTransmission();
}

bool ensRead(uint8_t reg, uint8_t* data, int n) {
  Wire.beginTransmission(ensAddr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)ensAddr, n) != n) return false;
  for (int i = 0; i < n; i++) data[i] = Wire.read();
  return true;
}

void ensBegin() {
  for (uint8_t a : {0x53, 0x52}) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { ensAddr = a; break; }
  }
  if (!ensAddr) return;
  uint8_t mode = 0x02;               // standard sensing
  ensWrite(0x10, &mode, 1);
}

void readSensors() {
  sensors_event_t h, t;
  if (ahtOK && aht.getEvent(&h, &t)) {
    tempC = t.temperature;
    humidity = h.relative_humidity;
    if (ensAddr) {                   // help the gas sensor compensate
      uint16_t tt = (tempC + 273.15) * 64, hh = humidity * 512;
      uint8_t env[4] = {(uint8_t)tt, (uint8_t)(tt >> 8),
                        (uint8_t)hh, (uint8_t)(hh >> 8)};
      ensWrite(0x13, env, 4);
    }
  }
  uint8_t d[6];
  if (ensAddr && ensRead(0x20, d, 6)) {
    ensState = (d[0] >> 2) & 3;      // 0 ok, 1 warming, 2 first start
    aqi = d[1] & 7;
    tvoc = d[2] | (d[3] << 8);
    eco2 = d[4] | (d[5] << 8);
  }
}

// ---------- Wi-Fi time ----------
void startSync() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASS);
  configTzTime(TIME_ZONE, "pool.ntp.org", "time.google.com");
  wifiOn = true;
  wifiStart = lastSync = millis();
}

void handleWiFi() {
  if (wifiOn && millis() - wifiStart > 30000) {   // off again to save power
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    wifiOn = false;
  }
  struct tm now;
  unsigned long wait = getLocalTime(&now, 0) ? 43200000UL : 300000UL;
  if (!wifiOn && millis() - lastSync > wait) startSync();
}

// ---------- Screen ----------
int batteryPercent() {
  long mv = 0;
  for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(BATTERY);
  float volts = mv / 16.0 * 2 / 1000.0;           // 220k + 220k divider
  return constrain((int)((volts - 3.3) / 0.9 * 100), 0, 100);
}

void printAt(int x, int y, int size, const char* text) {
  oled.setTextSize(size);
  oled.setCursor(x, y);
  oled.print(text);
}

void draw() {
  char s[32];
  oled.clearDisplay();
  if (page == 0) {                                // clock
    struct tm now;
    if (getLocalTime(&now, 0)) {
      strftime(s, sizeof s, "%H:%M", &now);
      printAt(4, 10, 4, s);
      strftime(s, sizeof s, "%a %d %b", &now);
      printAt(0, 52, 1, s);
    } else {
      printAt(0, 24, 1, "Getting time...");
    }
    snprintf(s, sizeof s, "%3d%%", batteryPercent());
    printAt(104, 52, 1, s);
  } else if (page == 1) {                         // climate
    printAt(0, 0, 1, "CLIMATE");
    if (ahtOK) {
      snprintf(s, sizeof s, "%.1f C", tempC);
      printAt(0, 16, 3, s);
      snprintf(s, sizeof s, "Humidity %.0f%%", humidity);
      printAt(0, 52, 1, s);
    } else {
      printAt(0, 24, 1, "AHT21 not found");
    }
  } else {                                        // air
    printAt(0, 0, 1, "AIR QUALITY");
    if (!ensAddr) {
      printAt(0, 24, 1, "ENS160 not found");
    } else if (ensState == 3) {
      printAt(0, 24, 1, "No valid reading");
    } else {
      const char* words[] = {"--", "Excellent", "Good", "Moderate",
                             "Poor", "Unhealthy"};
      printAt(0, 14, 2, words[constrain(aqi, 0, 5)]);
      snprintf(s, sizeof s, "eCO2 %d ppm", eco2);
      printAt(0, 36, 1, s);
      snprintf(s, sizeof s, "TVOC %d ppb", tvoc);
      printAt(0, 46, 1, s);
      if (ensState) printAt(0, 56, 1, "Warming up...");
    }
  }
  oled.display();
}

// Short press: next page. Hold 1 second: screen off/on.
void handleButton() {
  if (digitalRead(BUTTON) == HIGH) return;
  delay(30);
  if (digitalRead(BUTTON) == HIGH) return;
  unsigned long start = millis();
  while (digitalRead(BUTTON) == LOW && millis() - start < 1000) delay(10);
  if (millis() - start >= 1000) {
    screenOn = !screenOn;
    oled.ssd1306_command(screenOn ? SSD1306_DISPLAYON : SSD1306_DISPLAYOFF);
  } else if (screenOn) {
    page = (page + 1) % 3;
    draw();
  }
  while (digitalRead(BUTTON) == LOW) delay(10);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON, INPUT_PULLUP);
  Wire.begin(D4, D5);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    while (true) { Serial.println("OLED not found"); delay(1000); }
  }
  oled.setTextColor(SSD1306_WHITE);
  printAt(10, 24, 2, "AiroDesk");
  oled.display();
  ahtOK = aht.begin();
  ensBegin();
  startSync();
  delay(1500);
}

void loop() {
  handleButton();
  handleWiFi();
  if (millis() - lastRead >= 1000) {
    lastRead = millis();
    readSensors();
    if (screenOn) draw();
  }
  delay(10);
}
