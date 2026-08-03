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

// Some OLED panels have damaged rows along the very top edge. Everything
// drawn on the display is shifted DOWN by this many pixels so nothing is
// rendered in that dead band. Set to 0 for a healthy panel.
#define OLED_TOP_OFFSET 5

// ---------------------------------------------------------------------
//  Status RGB LED  (single 4-pin RGB LED: R, G, B + one common pin)
//  Common-cathode wiring: the common (4th) pin goes to GND and each colour
//  channel lights when its GPIO is driven HIGH.
//  Put a 220R resistor in series with EACH colour leg (R, G, B).
//
//  Shown colour per alert level:  NORMAL=green, WARNING=yellow(R+G), CRITICAL=red
// ---------------------------------------------------------------------
#define RGB_COMMON_ANODE 0                // 0 = common cathode (common->GND),
                                          // 1 = common anode  (common->3V3, inverted)
#define RGB_R           16                // D0  - green channel (moved off D5; D5 now drives the buzzer)
#define RGB_G           12                // D6  - blue channel (unused by alerts, wired for completeness)
#define RGB_B           13                // D7  - red channel

// ---------------------------------------------------------------------
//  Buzzer  (ACTIVE buzzer: 2 pins, + and -)
//  An active buzzer has its own oscillator, so a steady HIGH makes it sound.
//  Drive it on/off with digitalWrite -- do NOT use tone() (that toggles the
//  pin and the buzzer never gets a sustained voltage, so it stays silent).
//  On D5/GPIO14 (D8/GPIO15 didn't drive the buzzer reliably on this board).
//  Wiring:  buzzer (+) -> D5,  buzzer (-) -> GND.
// ---------------------------------------------------------------------
#define BUZZER_PIN      14                // D5

// ---------------------------------------------------------------------
//  Alert thresholds
//  Nodes send "smoke" already scaled to a 0..1000 range so the master
//  thresholds are independent of the node's ADC resolution.
// ---------------------------------------------------------------------
// SMOKE_WARN must match SMOKE_WARN_LOCAL in FireDetectorNode/config.h, so the
// node's own chirp and the master's chirp trip on the same whiff of gas.
// Raise BOTH together if clean air ever trips a warning.
#define SMOKE_WARN      120               // smoke level -> WARNING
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
