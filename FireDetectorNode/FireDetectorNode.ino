// =====================================================================
//  Wireless Modular Fire & Smoke Detection Network
//  SENSOR NODE   -   ESP32-C3 Super Mini  (also builds on ESP8266)
//
//  Cycle:  wake -> read MQ-2 + BME280 + battery -> local danger check
//          -> push to master over HTTP -> deep sleep -> repeat
//
//  All settings live in config.h
// =====================================================================

#include "config.h"
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

#if defined(ESP32)
  #include <WiFi.h>
  #include <HTTPClient.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <WiFiClient.h>
#endif

Adafruit_BME280 bme;
bool bmeOk = false;

// ---------------------------------------------------------------------------
void setup()
{
    Serial.begin(115200);
    delay(50);
    Serial.println();
    Serial.print(F("Node waking: "));
    Serial.println(NODE_ID);

    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(LED_PIN,    OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
    digitalWrite(LED_PIN,    LOW);

    Wire.begin(I2C_SDA, I2C_SCL);
    bmeOk = bme.begin(0x76) || bme.begin(0x77);
    if (!bmeOk) Serial.println(F("BME280 not found (continuing)"));

    // --- 1. Read sensors ---------------------------------------------------
    int   smoke = readSmoke();
    float temp  = bmeOk ? bme.readTemperature() : 0.0;
    int   batt  = readBatteryPercent();

    Serial.printf("smoke=%d  temp=%.1f C  batt=%d%%\n", smoke, temp, batt);

    // --- 2. Local danger -> buzzer + LED ----------------------------------
    bool danger = (smoke >= SMOKE_CRIT_LOCAL) || (temp >= TEMP_CRIT_LOCAL);
    if (danger)
    {
        Serial.println(F("LOCAL DANGER - sounding buzzer"));
        for (int i = 0; i < 5; i++)            // ~2.5 s of alarm before sleep
        {
            digitalWrite(BUZZER_PIN, HIGH);
            digitalWrite(LED_PIN,    HIGH);
            delay(250);
            digitalWrite(BUZZER_PIN, LOW);
            digitalWrite(LED_PIN,    LOW);
            delay(250);
        }
    }

    // --- 3. Send to master -------------------------------------------------
    if (connectWiFi())
    {
        sendReading(smoke, temp, batt);
    }
    else
    {
        Serial.println(F("Could not reach master AP"));
    }

    // --- 4. Deep sleep -----------------------------------------------------
    goToSleep();
}

void loop()
{
    // never reached: the node deep-sleeps at the end of setup()
}

// ---------------------------------------------------------------------------
//  Sensor reads
// ---------------------------------------------------------------------------
int readSmoke()
{
    long raw = analogRead(MQ2_PIN);
    long scaled = (raw * SMOKE_SCALE_MAX) / (long)ADC_MAX;
    if (scaled > SMOKE_SCALE_MAX) scaled = SMOKE_SCALE_MAX;
    return (int)scaled;
}

int readBatteryPercent()
{
#if BATTERY_ENABLED
    long raw = analogRead(BATT_PIN);
    float vadc = (raw / ADC_MAX) * 3.3;
    float vbat = vadc * BATT_DIVIDER;
    float pct  = (vbat - BATT_EMPTY_V) / (BATT_FULL_V - BATT_EMPTY_V) * 100.0;
    if (pct < 0)   pct = 0;
    if (pct > 100) pct = 100;
    return (int)pct;
#else
    return 100;   // battery sensing disabled on this board
#endif
}

// ---------------------------------------------------------------------------
//  Networking
// ---------------------------------------------------------------------------
bool connectWiFi()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(MASTER_SSID, MASTER_PASS);

    Serial.print(F("Joining "));
    Serial.print(MASTER_SSID);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_TIMEOUT_MS)
    {
        delay(250);
        Serial.print('.');
    }
    Serial.println();

    return WiFi.status() == WL_CONNECTED;
}

void sendReading(int smoke, float temp, int batt)
{
    String url = "http://" + String(MASTER_HOST) + ":" + String(MASTER_PORT) +
                 "/api/data?id=" + NODE_ID +
                 "&smoke=" + String(smoke) +
                 "&temp="  + String(temp, 1) +
                 "&batt="  + String(batt);

#if defined(ESP32)
    HTTPClient http;
    http.begin(url);
#elif defined(ESP8266)
    WiFiClient client;
    HTTPClient http;
    http.begin(client, url);
#endif

    int code = http.GET();
    Serial.print(F("POST -> "));
    Serial.print(code);
    if (code > 0) { Serial.print(F("  ")); Serial.print(http.getString()); }
    Serial.println();
    http.end();
}

// ---------------------------------------------------------------------------
//  Deep sleep
// ---------------------------------------------------------------------------
void goToSleep()
{
    Serial.printf("Sleeping for %d s\n\n", REPORT_INTERVAL_S);
    Serial.flush();

#if defined(ESP32)
    esp_sleep_enable_timer_wakeup((uint64_t)REPORT_INTERVAL_S * 1000000ULL);
    esp_deep_sleep_start();
#elif defined(ESP8266)
    // Requires D0 (GPIO16) wired to RST.
    ESP.deepSleep((uint64_t)REPORT_INTERVAL_S * 1000000ULL);
#endif
}
