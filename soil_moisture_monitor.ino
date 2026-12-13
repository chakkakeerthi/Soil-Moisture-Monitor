// ================= EXTERNAL DATA TO EDIT =================
#define BLYNK_TEMPLATE_ID "TMPL3puTwoThQ"
#define BLYNK_TEMPLATE_NAME "Soil moisture monitor"
#define BLYNK_AUTH_TOKEN "wxIwdmEURnThOhS6qEp2YGGuKp8xYmo2"

char ssid[] = "Keerthi's M16";              // <--- CHANGE THIS (2.4 GHz only)
char pass[] = "mellowww";          // <--- CHANGE THIS
// =========================================================

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <HTTPClient.h>
#include <BlynkSimpleEsp32.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// --- Hardware Pins (Unchanged) ---
#define SOIL_MOISTURE_PIN 34
#define RELAY_PIN         26

// --- Blynk Virtual Pins ---
#define VPIN_RAIN_CHANCE  V1   // New: Gauge/Value (0-100) for 3-hr Rain %
#define VPIN_GAUGE        V2   // Existing: Soil Moisture Gauge (0-100)
#define VPIN_STATUS       V3   // New: Label (String) for System Status
#define VPIN_DEMO_RAIN    V4   // New: Switch (0 or 1) to simulate 75% rain in demo

// --- Watering & Rain Thresholds ---
const int START_WATERING_BELOW = 30; // Start pump if moisture < 30%
const int STOP_WATERING_AT     = 70; // Stop pump once moisture >= 70%
const int RAIN_SKIP_THRESHOLD  = 60; // Skip watering if rain chance >= 60%

// --- Live Bengaluru Weather API (No API key needed) ---
const char* WEATHER_URL = "http://api.open-meteo.com/v1/forecast?latitude=12.9716&longitude=77.5946&hourly=precipitation_probability&forecast_hours=3&timezone=Asia%2FKolkata";

bool isPumpRunning = false;
bool demoRainMode = false;
int liveRainChance = 0;
BlynkTimer timer;

// Keeps your working 5V relay vs 3.3V ESP32 voltage fix
void setPump(bool turnOn)
{
  isPumpRunning = turnOn;
  if (turnOn) {
    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, LOW); // Pulls IN to 0V -> Relay ON
  } else {
    pinMode(RELAY_PIN, INPUT);    // Floats IN -> Relay OFF cleanly
  }
}

// Keeps your 10-reading smoothed moisture calculation
int getSmoothedMoisture()
{
  long total = 0;
  for (int i = 0; i < 10; i++) {
    total += analogRead(SOIL_MOISTURE_PIN);
    delay(10);
  }
  int avgRaw = total / 10;
  int moisture = map(avgRaw, 4095, 0, 0, 100);
  return constrain(moisture, 0, 100);
}

// Fetches max rain probability for the next 3 hours from Open-Meteo
void fetchRainForecast()
{
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.begin(WEATHER_URL);
  http.setTimeout(5000);
  int httpCode = http.GET();

  if (httpCode == 200) {
    String payload = http.getString();
    int startIdx = payload.indexOf("\"precipitation_probability\":[");
    if (startIdx != -1) {
      startIdx += 29;
      int endIdx = payload.indexOf("]", startIdx);
      String values = payload.substring(startIdx, endIdx);

      int maxProb = 0;
      int pos = 0;
      while (pos < values.length()) {
        int comma = values.indexOf(',', pos);
        if (comma == -1) comma = values.length();
        int val = values.substring(pos, comma).toInt();
        if (val > maxProb) maxProb = val;
        pos = comma + 1;
      }
      liveRainChance = maxProb;
      Serial.print("[Weather] Live 3-hr Max Rain Chance: ");
      Serial.print(liveRainChance);
      Serial.println("%");
    }
  } else {
    Serial.print("[Weather] HTTP Error: ");
    Serial.println(httpCode);
  }
  http.end();
}

void checkSoilAndWater()
{
  int moistureLevel = getSmoothedMoisture();
  int currentRainChance = demoRainMode ? 75 : liveRainChance;
  String statusText = "Soil Healthy";

  if (currentRainChance >= RAIN_SKIP_THRESHOLD) {
    if (isPumpRunning) setPump(false);
    statusText = (moistureLevel < START_WATERING_BELOW)
                   ? "Skipped: Rain Expected"
                   : "Rain Expected (OK)";
  } else {
    if (!isPumpRunning && moistureLevel < START_WATERING_BELOW) {
      setPump(true);
    } else if (isPumpRunning && moistureLevel >= STOP_WATERING_AT) {
      setPump(false);
    }
    statusText = isPumpRunning ? "Watering..." : "Soil Healthy";
  }

  if (Blynk.connected()) {
    Blynk.virtualWrite(VPIN_GAUGE, moistureLevel);
    Blynk.virtualWrite(VPIN_RAIN_CHANCE, currentRainChance);
    Blynk.virtualWrite(VPIN_STATUS, statusText);
  }

  Serial.print("Moisture: ");
  Serial.print(moistureLevel);
  Serial.print("% | Rain(3h): ");
  Serial.print(currentRainChance);
  Serial.print("% | Pump: ");
  Serial.print(isPumpRunning ? "ON" : "OFF");
  Serial.print(" | Status: ");
  Serial.println(statusText);
}

// Reacts instantly when you toggle the Demo Rain Switch on Blynk
BLYNK_WRITE(VPIN_DEMO_RAIN)
{
  demoRainMode = (param.asInt() == 1);
  Serial.println(demoRainMode ? ">>> DEMO RAIN ON (75%)" : ">>> DEMO RAIN OFF (Live Weather)");
  checkSoilAndWater();
}

void checkBlynkConnection()
{
  if (WiFi.status() == WL_CONNECTED && !Blynk.connected()) {
    Blynk.connect(3000);
  }
}

void setup()
{
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  setPump(false); // Starts with GPIO 26 floating -> Pump OFF

  Serial.begin(115200);
  pinMode(SOIL_MOISTURE_PIN, INPUT);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);
  Blynk.config(BLYNK_AUTH_TOKEN);

  // Fetch live weather 5 seconds after boot, then every 15 minutes
  timer.setTimeout(5000L, fetchRainForecast);
  timer.setInterval(900000L, fetchRainForecast);

  timer.setInterval(1000L, checkSoilAndWater);
  timer.setInterval(10000L, checkBlynkConnection);
}

void loop()
{
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.run();
  }
  timer.run();
}