// =====================================================================
//  SENSOR TEST SKETCH  -  MQ-2 + DHT11 only
//
//  Purpose: verify your wiring BEFORE flashing the real node firmware.
//  Just upload this, open the Serial Monitor at 115200 baud, and watch
//  the MQ-2 and DHT11 readings refresh every 5 seconds.
//
//  No WiFi, no deep sleep, no buzzer/LED - pure sensor read loop.
//  Pins below match FireDetectorNode/config.h.
//
//  Library needed: "DHT sensor library" (Adafruit) + "Adafruit Unified Sensor".
// =====================================================================

#include <DHT.h>

// ---- Pin map (same as the node's config.h) --------------------------
#if defined(ESP32)
  // ----- ESP32-C3 Super Mini -----
  #define MQ2_PIN    1          // ADC - MQ-2 analog out (AO)
  #define DHT_PIN    4          // DHT11 DATA line
  #define ADC_MAX    4095.0     // 12-bit ADC
#elif defined(ESP8266)
  // ----- ESP8266 NodeMCU -----
  #define MQ2_PIN    A0         // single ADC - MQ-2 analog out (AO)
  #define DHT_PIN    4          // D2 - DHT11 DATA line
  #define ADC_MAX    1023.0     // 10-bit ADC
#else
  // ----- Plain ESP32 / other -----
  #define MQ2_PIN    34         // change to your wired ADC pin
  #define DHT_PIN    4
  #define ADC_MAX    4095.0
#endif

#define DHT_TYPE         DHT11  // change to DHT22 if you swap the sensor
#define SMOKE_SCALE_MAX  1000   // raw ADC mapped to 0..1000 (same as node)
#define READ_EVERY_MS    5000   // print readings every 5 seconds

DHT dht(DHT_PIN, DHT_TYPE);

void setup()
{
    Serial.begin(115200);
    delay(100);
    Serial.println();
    Serial.println(F("===================================="));
    Serial.println(F("  Sensor test: MQ-2 + DHT11"));
    Serial.println(F("  Reading every 5 s. Ctrl to reset."));
    Serial.println(F("===================================="));

    dht.begin();

    // MQ-2 note: the heater needs ~20-60 s to warm up after power-on
    // before its readings settle. Early values will read high/unstable.
    Serial.println(F("NOTE: let the MQ-2 warm up ~30 s for stable values.\n"));
}

void loop()
{
    // --- MQ-2 smoke / gas ------------------------------------------------
    long raw    = analogRead(MQ2_PIN);
    long scaled = (raw * SMOKE_SCALE_MAX) / (long)ADC_MAX;
    if (scaled > SMOKE_SCALE_MAX) scaled = SMOKE_SCALE_MAX;

    // --- DHT11 temp / humidity ------------------------------------------
    float temp = dht.readTemperature();   // deg C
    float hum  = dht.readHumidity();      // %RH

    // --- Print -----------------------------------------------------------
    Serial.print(F("MQ-2  raw="));
    Serial.print(raw);
    Serial.print(F("  scaled(0-1000)="));
    Serial.print(scaled);

    Serial.print(F("   |   DHT11  "));
    if (isnan(temp) || isnan(hum))
    {
        Serial.println(F("READ FAILED (check DATA pin / pull-up / wiring)"));
    }
    else
    {
        Serial.print(F("temp="));
        Serial.print(temp, 1);
        Serial.print(F(" C  hum="));
        Serial.print(hum, 0);
        Serial.println(F(" %"));
    }

    delay(READ_EVERY_MS);
}
