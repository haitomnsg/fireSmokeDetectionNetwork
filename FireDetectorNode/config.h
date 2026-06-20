#ifndef NODE_CONFIG_H
#define NODE_CONFIG_H

// =====================================================================
//  Fire & Smoke Detection Network  -  SENSOR NODE
//
//  A node connects to the master's WiFi Access Point, reads the MQ-2
//  smoke sensor and DHT11 temperature/humidity sensor, pushes the
//  readings to the master over HTTP, sounds a local buzzer on danger,
//  then deep sleeps to save battery.
//
//  Builds on BOTH ESP32-C3 (recommended, per manual) and ESP8266.
//  Set NODE_ID uniquely for every node (NODE_01, NODE_02, ...).
// =====================================================================

#define NODE_ID            "NODE_01"

// ---- Master Access Point (must match the master's config.h) ----------
#define MASTER_SSID        "FireDetector"
#define MASTER_PASS        "12345678"
#define MASTER_HOST        "192.168.4.1"     // softAP gateway IP
#define MASTER_PORT        80

// ---- Reporting / sleep ----------------------------------------------
#define REPORT_INTERVAL_S  20                // wake -> read -> send every N s
#define WIFI_TIMEOUT_MS    10000             // give up joining AP after this

// ---- Smoke scaling ---------------------------------------------------
// Raw ADC is mapped to a 0..1000 range so the master's thresholds are
// independent of the board's ADC resolution.
#define SMOKE_SCALE_MAX    1000

// ---- Local danger thresholds (for the node's own buzzer) -------------
// Keep in sync with the master (config.h) for consistent behaviour.
#define SMOKE_CRIT_LOCAL   600
#define TEMP_CRIT_LOCAL    60.0

// ---- DHT11 sensor type ----------------------------------------------
// The DHT11 is a single-wire digital temperature/humidity sensor (NOT
// I2C like the old BME280). DHT_PIN is set per board below.
#define DHT_TYPE           DHT11             // DHT11 (blue). Use DHT22 if you swap in an AM2302.

// =====================================================================
//  Per-board pin map
// =====================================================================
#if defined(ESP32)
  // ----- ESP32-C3 Super Mini -----
  #define MQ2_PIN          1     // ADC1 - MQ-2 analog out
  #define DHT_PIN          4     // DHT11 single-wire DATA line
  #define BUZZER_PIN       3
  #define LED_PIN          10
  #define ADC_MAX          4095.0

#elif defined(ESP8266)
  // ----- ESP8266 NodeMCU -----
  // The single ADC (A0) is used for the MQ-2 smoke sensor.
  #define MQ2_PIN          A0
  #define DHT_PIN          4     // D2 - DHT11 single-wire DATA line
  #define BUZZER_PIN       14    // D5
  #define LED_PIN          12    // D6
  #define ADC_MAX          1023.0
  // For deep sleep to work, wire D0 (GPIO16) to RST on the NodeMCU.
#endif

#endif
