#ifndef CONFIG_H
#define CONFIG_H

// =====================================================================
//  Fire & Smoke Detection Network  -  MASTER (Monitoring Station)
//  Board: ESP8266 (NodeMCU / Wemos D1 mini)
//
//  This file is the single place to change pins, thresholds and the
//  WiFi credentials. Every other module includes this header.
// =====================================================================

// ---------------------------------------------------------------------
//  WiFi Access Point
//  The master creates its own WiFi network. Sensor nodes connect to it
//  and push their readings. Default gateway IP is 192.168.4.1
// ---------------------------------------------------------------------
#define AP_SSID         "FireDetector"
#define AP_PASS         "12345678"        // min 8 chars, or "" for open AP

// ---------------------------------------------------------------------
//  OLED Display (SSD1306, I2C)
//  NodeMCU labels:  D2 = GPIO4 (SDA),  D1 = GPIO5 (SCL)
// ---------------------------------------------------------------------
#define I2C_SDA         4                 // D2
#define I2C_SCL         5                 // D1
#define OLED_WIDTH      128
#define OLED_HEIGHT     64
#define OLED_ADDR       0x3C              // common SSD1306 address (some are 0x3D)
#define OLED_ROTATE_MS  4000              // how long each screen is shown

// ---------------------------------------------------------------------
//  Status LEDs  (each LED through a 220R resistor to GND)
// ---------------------------------------------------------------------
#define LED_GREEN       14                // D5  - all normal
#define LED_YELLOW      12                // D6  - warning
#define LED_RED         13                // D7  - critical

// ---------------------------------------------------------------------
//  Buzzer  (active buzzer, on/off only)
//  D0 = GPIO16 is used because it has no boot-time restriction.
// ---------------------------------------------------------------------
#define BUZZER_PIN      16                // D0

// ---------------------------------------------------------------------
//  Alert thresholds
//  Nodes send "smoke" already scaled to a 0..1000 range so the master
//  thresholds are independent of the node's ADC resolution.
// ---------------------------------------------------------------------
#define SMOKE_WARN      300               // smoke level -> WARNING
#define SMOKE_CRIT      600               // smoke level -> CRITICAL
#define TEMP_WARN       45.0              // deg C       -> WARNING
#define TEMP_CRIT       60.0              // deg C       -> CRITICAL

// ---------------------------------------------------------------------
//  Timing
// ---------------------------------------------------------------------
#define NODE_TIMEOUT_MS 30000UL           // node marked OFFLINE after this

// ---------------------------------------------------------------------
//  Alert level codes (worst condition across all online nodes)
// ---------------------------------------------------------------------
#define LEVEL_NORMAL    0
#define LEVEL_WARNING   1
#define LEVEL_CRITICAL  2

#endif
