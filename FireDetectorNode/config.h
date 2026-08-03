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
// A lighter only holds the MQ-2 above the alarm line for ~10 s, so the
// node has to look more often than that or it will sleep straight
// through the event. 10 s sleep + ~5 s awake = a look roughly every 15 s.
// Raise this back to 20-30 for longer battery life once you've demoed it.
#define REPORT_INTERVAL_S  10                // wake -> read -> send every N s
#define WIFI_TIMEOUT_MS    10000             // give up joining AP after this

// ---- Smoke scaling ---------------------------------------------------
// Raw ADC is mapped to a 0..1000 range so the master's thresholds are
// independent of the board's ADC resolution.
#define SMOKE_SCALE_MAX    1000

// ---- MQ-2 calibration (per sensor!) ----------------------------------
// Every MQ-2 sits at a different resting level, so a fixed threshold on
// the raw reading is either deaf or permanently screaming. Instead the
// raw value is turned into a baseline-relative 0..1000 "smoke index":
//
//     index = (scaled - SMOKE_BASELINE) / SMOKE_SPAN * 1000
//
//   SMOKE_BASELINE - what THIS sensor reads in clean air
//   SMOKE_SPAN     - how far above that counts as full scale
//
// Run SmokeCalibration/SmokeCalibration.ino on the node board and paste
// the two numbers it prints here. See docs/calibration.md.
// Measured 2026-07-29 on NODE_01's sensor:
//   clean air  mean 293.6  (sd 4.75, noise band 29.2)
//   lighter    peak 702.8  (+409 above baseline)
// => WARNING at scaled 417 (+42%), CRITICAL at scaled 540 (+84%).
//    Clean-air noise lands at index 71 - nowhere near the 300 warning line.
#define SMOKE_BASELINE     294               // <-- from the calibration sketch
#define SMOKE_SPAN         409               // <-- from the calibration sketch

// ADC reads averaged per measurement (kills single-sample jitter).
#define SMOKE_SAMPLES      16

// The node is asleep most of the time, so a short lighter puff can fall
// entirely between two wakes. While awake it watches the MQ-2 for this
// long and reports the HIGHEST reading, which widens the window a node
// can catch an event in.
#define SMOKE_WATCH_MS     2000

// A cold MQ-2 reads sky-high until its heater settles, which would fire
// the buzzer the moment the battery is connected. On a power-on boot the
// node waits this long before its first reading; on a deep-sleep wake it
// doesn't (the heater never stopped).
#define MQ2_WARMUP_MS      60000UL

// ---- Local danger thresholds (for the node's own buzzer) -------------
// Applied to the calibrated index above, so keep them in sync with the
// master (config.h) for consistent behaviour.
//
// TWO levels, so a small amount of gas is not ignored:
//
//   WARNING  - a whiff. Short double chirp, and the master (which gets the
//              same index) starts its own slow WARNING chirp.
//   CRITICAL - a real fire signature. 2.5 s of alarm before the radio.
//
// SMOKE_WARN_LOCAL sits above the measured clean-air noise ceiling: the
// calibration run showed a noise band of 29 scaled counts, which is index
// ~71. 120 leaves ~1.7x headroom above that. If the node chirps in clean
// air, this number is too low for YOUR sensor - raise it to 150-180.
// Keep it identical to SMOKE_WARN in FireDetectorMaster/config.h.
#define SMOKE_WARN_LOCAL   120
#define TEMP_WARN_LOCAL    45.0
#define SMOKE_CRIT_LOCAL   600
#define TEMP_CRIT_LOCAL    60.0

// Buzzer pattern for the local WARNING chirp (short - the node is on a
// battery and a whiff is not an evacuation signal).
#define WARN_BEEPS         2
#define WARN_BEEP_ON_MS    80
#define WARN_BEEP_OFF_MS   120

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
  #define ADC_MAX          4095.0

#elif defined(ESP8266)
  // ----- ESP8266 NodeMCU -----
  // The single ADC (A0) is used for the MQ-2 smoke sensor.
  #define MQ2_PIN          A0
  #define DHT_PIN          4     // D2 - DHT11 single-wire DATA line
  #define BUZZER_PIN       14    // D5
  #define ADC_MAX          1023.0
  // For deep sleep to work, wire D0 (GPIO16) to RST on the NodeMCU.
#endif

#endif
