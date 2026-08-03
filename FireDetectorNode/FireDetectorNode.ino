// =====================================================================
//  Wireless Modular Fire & Smoke Detection Network
//  SENSOR NODE   -   ESP32-C3 Super Mini  (also builds on ESP8266)
//
//  Cycle:  wake -> read MQ-2 + DHT11 -> local danger check
//          -> push to master over HTTP -> deep sleep -> repeat
//
//  All settings live in config.h
// =====================================================================

#include "config.h"
#include <DHT.h>

#if defined(ESP32)
  #include <WiFi.h>
  #include <HTTPClient.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <WiFiClient.h>
  extern "C" {
    #include "user_interface.h"    // REASON_DEEP_SLEEP_AWAKE
  }
#endif

DHT dht(DHT_PIN, DHT_TYPE);

// ---------------------------------------------------------------------------
void setup()
{
    Serial.begin(115200);
    delay(50);
    Serial.println();
    Serial.print(F("Node waking: "));
    Serial.println(NODE_ID);

    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);

    dht.begin();
    delay(50);   // DHT11 needs a moment after power-up before the first read

    // --- 0. Let the MQ-2 heater settle on a cold start ---------------------
    // A fresh battery lands here: the node warms up, then rejoins the master
    // on its own. Nothing has to be pressed or reconfigured.
    if (isColdBoot())
    {
        Serial.printf("Cold boot: MQ-2 warm-up %lu s\n", MQ2_WARMUP_MS / 1000UL);
        delay(MQ2_WARMUP_MS);
    }

    // --- 1. Read sensors ---------------------------------------------------
    int   smoke = readSmoke();
    float temp  = dht.readTemperature();      // deg C, NaN if read failed
    float hum   = dht.readHumidity();         // %RH,  NaN if read failed

    if (isnan(temp)) { Serial.println(F("DHT11 temp read failed")); temp = 0.0; }
    if (isnan(hum))  { hum = 0.0; }

    Serial.printf("smoke=%d  temp=%.1f C  hum=%.0f%%\n", smoke, temp, hum);

    // --- 2. Local danger -> buzzer ----------------------------------------
    // Two levels. Even a whiff of gas is audible at the node, and because the
    // same index goes to the master in step 3, the master starts chirping too.
    // This runs BEFORE the radio comes up on purpose: if the master is off,
    // out of range or crashed, the node in the room still makes noise.
    soundLocal(localLevel(smoke, temp));

    // --- 3. Send to master -------------------------------------------------
    if (connectWiFi())
    {
        sendReading(smoke, temp, hum);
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
//  Local alarm
// ---------------------------------------------------------------------------
// Mirrors the master's nodeLevel(): 0 = NORMAL, 1 = WARNING, 2 = CRITICAL.
// Either condition trips it, never both - a smouldering fire makes smoke long
// before heat, a flash fire does the reverse.
int localLevel(int smoke, float temp)
{
    if (smoke >= SMOKE_CRIT_LOCAL || temp >= TEMP_CRIT_LOCAL) return 2;
    if (smoke >= SMOKE_WARN_LOCAL || temp >= TEMP_WARN_LOCAL) return 1;
    return 0;
}

// Blocking on purpose: the node has nothing else to do, and a few seconds of
// alarm before transmitting is the correct priority.
static void beep(int times, int onMs, int offMs)
{
    for (int i = 0; i < times; i++)
    {
        digitalWrite(BUZZER_PIN, HIGH);
        delay(onMs);
        digitalWrite(BUZZER_PIN, LOW);
        delay(offMs);
    }
}

void soundLocal(int level)
{
    if (level == 2)
    {
        Serial.println(F("LOCAL CRITICAL - sounding buzzer"));
        beep(5, 250, 250);                     // ~2.5 s of alarm
    }
    else if (level == 1)
    {
        Serial.println(F("LOCAL WARNING - gas detected, chirping"));
        beep(WARN_BEEPS, WARN_BEEP_ON_MS, WARN_BEEP_OFF_MS);
    }
}

// ---------------------------------------------------------------------------
//  Sensor reads
// ---------------------------------------------------------------------------
// Returns the calibrated 0..1000 smoke index (see SMOKE_BASELINE /
// SMOKE_SPAN in config.h). Clean air reads ~0, a lighter reads 600+.
//
// Watches the sensor for SMOKE_WATCH_MS and keeps the highest reading:
// the MQ-2 rises and falls over seconds, and a single snapshot taken at
// the wrong instant would miss the whole event.
int readSmoke()
{
    long peak = 0;
    unsigned long start = millis();

    do
    {
        long sum = 0;
        for (uint8_t i = 0; i < SMOKE_SAMPLES; i++)
        {
            sum += analogRead(MQ2_PIN);
            delay(2);
        }
        long raw    = sum / SMOKE_SAMPLES;
        long scaled = (raw * SMOKE_SCALE_MAX) / (long)ADC_MAX;
        if (scaled > peak) peak = scaled;
        delay(50);
    }
    while (millis() - start < SMOKE_WATCH_MS);

    long index = ((peak - SMOKE_BASELINE) * SMOKE_SCALE_MAX) / SMOKE_SPAN;
    if (index < 0)               index = 0;
    if (index > SMOKE_SCALE_MAX) index = SMOKE_SCALE_MAX;

    Serial.printf("MQ-2 peak scaled=%ld -> index=%ld (baseline %d, span %d)\n",
                  peak, index, SMOKE_BASELINE, SMOKE_SPAN);
    return (int)index;
}

// True only on a real power-on / reset, not on a deep-sleep wake.
bool isColdBoot()
{
#if defined(ESP32)
    return esp_sleep_get_wakeup_cause() != ESP_SLEEP_WAKEUP_TIMER;
#elif defined(ESP8266)
    return ESP.getResetInfoPtr()->reason != REASON_DEEP_SLEEP_AWAKE;
#else
    return true;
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

void sendReading(int smoke, float temp, float hum)
{
    String url = "http://" + String(MASTER_HOST) + ":" + String(MASTER_PORT) +
                 "/api/data?id=" + NODE_ID +
                 "&smoke=" + String(smoke) +
                 "&temp="  + String(temp, 1) +
                 "&hum="   + String(hum, 0);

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
