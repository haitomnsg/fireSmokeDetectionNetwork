# Wiring Guide — Fire & Smoke Detection Network

This guide covers the **ESP8266 build** of the project.

- **Master / Monitoring Station** → ESP8266 (NodeMCU or Wemos D1 mini)
- **Sensor Node** → ESP32-C3 Super Mini *(recommended)* or ESP8266 NodeMCU

> NodeMCU pin labels (D0–D8) and their real GPIO numbers are different.
> The firmware uses GPIO numbers; this guide lists both.

---

## 1. Master / Monitoring Station (ESP8266 NodeMCU)

![Master wiring diagram](wiring_master.svg)

### Pin map

| Peripheral        | Signal | NodeMCU pin | GPIO  | Notes                          |
|-------------------|--------|-------------|-------|--------------------------------|
| OLED SSD1306      | SDA    | D2          | 4     | I²C data                       |
| OLED SSD1306      | SCL    | D1          | 5     | I²C clock                      |
| OLED SSD1306      | VCC    | 3V3         | —     | 3.3 V                          |
| OLED SSD1306      | GND    | GND         | —     |                                |
| Green LED         | +      | D5          | 14    | "all normal" → 220 Ω to GND    |
| Yellow LED        | +      | D6          | 12    | "warning" → 220 Ω to GND       |
| Red LED           | +      | D7          | 13    | "critical" → 220 Ω to GND      |
| Active buzzer     | I/O    | D0          | 16    | on/off; boot-safe pin          |
| Active buzzer     | VCC/GND| 3V3 / GND   | —     | 3-pin module                   |

### Connection diagram

```
                     ESP8266 NodeMCU (Master)
                  ┌───────────────────────────┐
   OLED SDA ──────┤ D2 (GPIO4)        3V3 ├────── OLED VCC, Buzzer VCC
   OLED SCL ──────┤ D1 (GPIO5)        GND ├────── common GND rail
                  │                          │
  Green LED ──[220Ω]──┤ D5 (GPIO14)          │
 Yellow LED ──[220Ω]──┤ D6 (GPIO12)          │
    Red LED ──[220Ω]──┤ D7 (GPIO13)          │
     Buzzer ─────────┤ D0 (GPIO16)           │
                  │                          │
                  │   USB  ◄── 5 V power     │
                  └───────────────────────────┘

  LED:    GPIO ──[220Ω]──►|── GND      (long leg / anode to resistor)
  OLED:   I²C device, address 0x3C (some boards 0x3D)
  Buzzer: ACTIVE type (built-in tone). 3-pin module: VCC, GND, I/O→D0.
```

### Notes
- Power the master from USB (5 V). The OLED and buzzer run from the **3V3** pin.
- All grounds must share a common rail (OLED, LEDs, buzzer, ESP8266).
- If the OLED stays blank, it is almost always the I²C **address** (try `0x3D`)
  or SDA/SCL swapped.

---

## 2. Sensor Node — ESP32-C3 Super Mini (recommended)

### Pin map

| Peripheral        | Signal | GPIO | Notes                                |
|-------------------|--------|------|--------------------------------------|
| MQ-2 smoke sensor | A0     | 1    | analog out → ADC1                    |
| MQ-2 smoke sensor | VCC    | 5V   | **MQ-2 heater needs 5 V**            |
| MQ-2 smoke sensor | GND    | GND  |                                      |
| BME280            | SDA    | 8    | I²C data                             |
| BME280            | SCL    | 9    | I²C clock                            |
| BME280            | VCC    | 3V3  |                                      |
| Buzzer            | I/O    | 3    | local alarm                          |
| Status LED        | +      | 10   | 220 Ω to GND                         |
| Battery sense     | —      | 0    | 18650 via 2:1 divider (100k/100k)    |

### Connection diagram

```
                    ESP32-C3 Super Mini (Node)
                  ┌───────────────────────────┐
  MQ-2 AO ────────┤ GPIO1 (ADC)         5V ├──── MQ-2 VCC
  BME SDA ────────┤ GPIO8              3V3 ├──── BME280 VCC
  BME SCL ────────┤ GPIO9              GND ├──── common GND
   Buzzer ────────┤ GPIO3                    │
  LED ─[220Ω]─────┤ GPIO10                   │
  Vbatt/2 ────────┤ GPIO0 (ADC)              │
                  └───────────────────────────┘

  Battery divider (read 4.2 V on a 3.3 V ADC):

     +Vbatt ──[100kΩ]──┬──[100kΩ]── GND
                        │
                        └──► GPIO0 (ADC)
```

### Power (TP4056 + 18650)

```
  18650 ─┬─ B+ ─┐                  ┌─ OUT+ ─┬─► ESP32-C3 5V / VIN
         │      │  TP4056 module   │        └─► MQ-2 VCC (5V)*
         └─ B- ─┘                  └─ OUT- ─── common GND

  *MQ-2 needs ~5 V for its heater. A bare 18650 is ~3.7-4.2 V, which is
   marginal. For reliable smoke sensing, power MQ-2 from USB 5 V during
   testing, or add a boost converter to 5 V.

  Power switch: in series with the battery B+ line (or TP4056 OUT+).
```

---

## 3. Sensor Node — ESP8266 NodeMCU variant

Use this only if you don't have an ESP32-C3. The firmware (`FireDetectorNode`)
auto-detects the board.

| Peripheral        | Signal | NodeMCU pin | GPIO | Notes                         |
|-------------------|--------|-------------|------|-------------------------------|
| MQ-2 smoke sensor | A0     | A0          | —    | single ADC                    |
| BME280            | SDA    | D2          | 4    |                               |
| BME280            | SCL    | D1          | 5    |                               |
| Buzzer            | I/O    | D5          | 14   |                               |
| Status LED        | +      | D6          | 12   | 220 Ω to GND                  |
| **Deep-sleep**    | wake   | D0 → RST    | 16   | **jumper D0 to RST**          |

### Important ESP8266 node notes
- **Deep sleep requires a jumper from `D0` (GPIO16) to `RST`.** Without it the
  node will not wake. Remove the jumper while flashing if uploads fail.
- The ESP8266 has only **one ADC (A0)**, used for the MQ-2 sensor, so battery
  percentage is **disabled** (`BATTERY_ENABLED 0`) and reported as 100 %.
- A0 on a NodeMCU already has an onboard divider to ~3.3 V — feed the MQ-2
  analog output directly.

---

## 4. System overview

```
   ┌──────────────┐        WiFi (SoftAP)        ┌──────────────────────┐
   │  Sensor Node │  ── HTTP GET /api/data ──►  │   MASTER (ESP8266)    │
   │  MQ-2 + BME  │      192.168.4.1            │  OLED + LEDs + Buzzer │
   │  + buzzer    │                             │  Web dashboard :80    │
   └──────────────┘                             └──────────┬───────────┘
   ┌──────────────┐                                         │
   │  Sensor Node │  ── HTTP GET /api/data ──►              ▼
   │     ...      │                              Browser → http://192.168.4.1
   └──────────────┘
```

The master is a **self-contained access point** — no home router, no PC, and no
MQTT broker are required. Nodes join the `FireDetector` WiFi network and push
readings straight to the master, which aggregates them, shows them on the OLED,
drives the alarm, and serves the live dashboard.
