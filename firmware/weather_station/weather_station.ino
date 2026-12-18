// ESP32 IoT weather station firmware
#include <WiFi.h>
#include <ThingSpeak.h>
#include <Wire.h>
#include <DHT.h>
#include <Adafruit_BMP280.h>
#include <LiquidCrystal_I2C.h>
#include "secrets.h"

constexpr uint8_t DHT_PIN = 4, RAIN_PIN = 27, MQ_PIN = 34;
constexpr uint8_t SDA_PIN = 21, SCL_PIN = 22;
constexpr uint8_t LCD_ADDRESS = 0x27;
constexpr bool RAIN_ACTIVE_LOW = true;
constexpr unsigned long SAMPLE_MS = 30000;
constexpr unsigned long WIFI_RETRY_MS = 15000;
constexpr size_t PRESSURE_SAMPLES = 21;  // 10-minute lookback
constexpr float DROP_HPA = 1.0f;         // experimental, adjust locally

DHT dht(DHT_PIN, DHT11);
Adafruit_BMP280 bmp;
LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);
WiFiClient client;
float history[PRESSURE_SAMPLES];
size_t nextPressure = 0, pressureCount = 0;
bool bmpReady = false, trendReady = false, fallingPressure = false;
float temperature = NAN, humidity = NAN, pressure = NAN;
int mqRaw = 0;
bool rain = false;
unsigned long lastSample = 0, lastWiFiRetry = 0, lastDisplay = 0;
unsigned int page = 0;

void line(uint8_t row, const String& value) {
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < 16; ++i)
    lcd.print(i < value.length() ? value[i] : ' ');
}

void updateDisplay() {
  switch (page++ % 3) {
    case 0:
      line(0, "Temp: " + (isnan(temperature) ? String("--") : String(temperature, 1)) + " C");
      line(1, "Humidity: " + (isnan(humidity) ? String("--") : String(humidity, 0)) + "%");
      break;
    case 1:
      line(0, "P: " + (isnan(pressure) ? String("--") : String(pressure, 1)) + " hPa");
      line(1, !trendReady ? "Trend: waiting" : fallingPressure ? "Pressure falling" : "Trend: stable/up");
      break;
    default:
      line(0, rain ? "Rain: detected" : "Rain: no");
      line(1, "Gas ADC: " + String(mqRaw));
  }
}

void sampleSensors() {
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();
  pressure = bmpReady ? bmp.readPressure() / 100.0f : NAN;
  const bool low = digitalRead(RAIN_PIN) == LOW;
  rain = RAIN_ACTIVE_LOW ? low : !low;
  uint32_t sum = 0;
  for (int i = 0; i < 16; ++i) sum += analogRead(MQ_PIN);
  mqRaw = sum / 16;

  if (!isfinite(pressure) || pressure <= 0) {
    pressureCount = nextPressure = 0;
    trendReady = false;
    fallingPressure = false;
    pressure = NAN;
  } else {
    trendReady = pressureCount >= PRESSURE_SAMPLES - 1;
    if (trendReady) {
      size_t oldest = (nextPressure + 1) % PRESSURE_SAMPLES;
      fallingPressure = history[oldest] - pressure >= DROP_HPA;
    }
    history[nextPressure] = pressure;
    nextPressure = (nextPressure + 1) % PRESSURE_SAMPLES;
    if (pressureCount < PRESSURE_SAMPLES) ++pressureCount;
  }

  Serial.printf("T: %.1f C | RH: %.1f %% | P: %.1f hPa | Rain: %d | Gas ADC: %d\n",
                temperature, humidity, pressure, rain, mqRaw);

  if (WiFi.status() != WL_CONNECTED) return;
  // Fields with failed readings are omitted. Every update remains >=30 s apart.
  if (isfinite(temperature)) ThingSpeak.setField(1, temperature);
  if (isfinite(humidity)) ThingSpeak.setField(2, humidity);
  if (isfinite(pressure)) ThingSpeak.setField(3, pressure);
  ThingSpeak.setField(4, int(rain));
  ThingSpeak.setField(5, mqRaw);  // relative gas reading, not a calibrated AQI
  if (trendReady) ThingSpeak.setField(6, int(fallingPressure));
  int status = ThingSpeak.writeFields(THINGSPEAK_CHANNEL, THINGSPEAK_WRITE_KEY);
  Serial.printf("ThingSpeak HTTP status: %d\n", status);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  dht.begin();
  bmpReady = bmp.begin(0x76) || bmp.begin(0x77);
  if (!bmpReady) Serial.println("BMP280 not found; pressure unavailable.");
  pinMode(RAIN_PIN, INPUT);
  analogReadResolution(12);
  lcd.init();
  lcd.backlight();
  line(0, "Weather station");
  line(1, "Starting...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  ThingSpeak.begin(client);
  delay(2000);  // initial DHT settling time\n  lastSample = millis();\n  sampleSensors();
}

void loop() {
  const unsigned long now = millis();
  if (WiFi.status() != WL_CONNECTED && now - lastWiFiRetry >= WIFI_RETRY_MS) {
    lastWiFiRetry = now;
    WiFi.reconnect();
  }
  if (now - lastSample >= SAMPLE_MS) {
    lastSample = now;
    sampleSensors();
  }
  if (now - lastDisplay >= 3000) {
    lastDisplay = now;
    updateDisplay();
  }
  delay(10);
}
