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
| RGB LED           | R      | D7          | 13    | red channel, driven direct     |
| RGB LED           | G      | D0          | 16    | green channel, driven direct   |
| RGB LED           | B      | D6          | 12    | blue channel, driven direct    |
| RGB LED           | common | GND         | —     | common **cathode** → GND       |
| Active buzzer     | +      | D5          | 14    | on/off (D8 was unreliable here)|
| Active buzzer     | –      | GND         | —     | 2-pin buzzer                   |

### Connection diagram

```
                     ESP8266 NodeMCU (Master)
                  ┌───────────────────────────┐
   OLED SDA ──────┤ D2 (GPIO4)        3V3 ├────── OLED VCC
   OLED SCL ──────┤ D1 (GPIO5)        GND ├────── common GND rail
                  │                          │
 RGB LED  R ──────────┤ D7 (GPIO13)           │
 RGB LED  G ──────────┤ D0 (GPIO16)           │
 RGB LED  B ──────────┤ D6 (GPIO12)           │
 RGB common ─────────────────── GND          │
   Buzzer + ─────────┤ D5 (GPIO14)           │
   Buzzer – ─────────────────── GND          │
                  │                          │
                  │   USB  ◄── 5 V power     │
                  └───────────────────────────┘

  RGB LED: common-CATHODE — common pin → GND, each colour leg → its GPIO direct.
           A colour lights when its GPIO is HIGH (green=normal,
           yellow=red+green=warning, red=critical).
  OLED:    I²C device, address 0x3C (some boards 0x3D).
  Buzzer:  ACTIVE type — built-in oscillator, so a steady HIGH sounds it.
           Driven on/off (digitalWrite) on D5/GPIO14 — do NOT use tone().
```

### Notes
- Power the master from USB (5 V). The OLED runs from the **3V3** pin; the
  active buzzer is driven directly by the GPIO (no separate VCC).
- All grounds must share a common rail (OLED, RGB LED common, buzzer –, ESP8266).
- If the OLED stays blank, it is almost always the I²C **address** (try `0x3D`)
  or SDA/SCL swapped.

---

## 2. Sensor Node — ESP32-C3 Super Mini (recommended)

![Node wiring diagram](wiring_node.svg)

### Pin map

| Peripheral        | Signal | GPIO | Notes                                |
|-------------------|--------|------|--------------------------------------|
| MQ-2 smoke sensor | A0     | 1    | analog out → ADC1                    |
| MQ-2 smoke sensor | VCC    | 5V   | **MQ-2 heater needs 5 V**            |
| MQ-2 smoke sensor | GND    | GND  |                                      |
| DHT11             | DATA   | 4    | single-wire digital (10 kΩ pull-up)  |
| DHT11             | VCC    | 3V3  | 3.3 V                                |
| DHT11             | GND    | GND  |                                      |
| Buzzer            | I/O    | 3    | local alarm                          |

> The node runs from a **replaceable 18650 cell** — there is no on-board
> charger and no battery-percentage sensing. When a cell runs down, swap it;
> the node cold-boots, warms the MQ-2 and rejoins the master by itself.

### Connection diagram

```
                    ESP32-C3 Super Mini (Node)
                  ┌───────────────────────────┐
  MQ-2 AO ────────┤ GPIO1 (ADC)         5V ├──── MQ-2 VCC
 DHT11 DATA ──────┤ GPIO4              3V3 ├──── DHT11 VCC / MQ-2 logic
   Buzzer ────────┤ GPIO3              GND ├──── common GND
                  └───────────────────────────┘

  DHT11: 3-pin modules already include the 10 kΩ pull-up on DATA. With a
         bare 4-pin DHT11, add a 10 kΩ resistor from DATA to VCC.
```

### Power (18650 in a holder)

```
  18650 holder ─┬─ + ──────────► ESP32-C3 5V / VIN
                │               └────────────► MQ-2 VCC (5V)*
                └─ − ─────────────────────────── common GND

  *MQ-2 needs ~5 V for its heater. A bare 18650 is ~3.7-4.2 V, which is
   marginal. For reliable smoke sensing, power MQ-2 from USB 5 V during
   testing, or add a boost converter to 5 V.

  There is no power switch and no charging circuit on the node. The cell
  is a consumable:
  when it goes flat the node simply stops reporting and the master marks
  it OFFLINE after 30 s. Drop in a charged cell and it comes back on its
  own — no button, no re-pairing, no master-side change.
```

---

## 3. Sensor Node — ESP8266 NodeMCU variant

Use this only if you don't have an ESP32-C3. The firmware (`FireDetectorNode`)
auto-detects the board.

| Peripheral        | Signal | NodeMCU pin | GPIO | Notes                         |
|-------------------|--------|-------------|------|-------------------------------|
| MQ-2 smoke sensor | A0     | A0          | —    | single ADC                    |
| DHT11             | DATA   | D2          | 4    | single-wire (10 kΩ pull-up)   |
| Buzzer            | I/O    | D5          | 14   |                               |
| **Deep-sleep**    | wake   | D0 → RST    | 16   | **jumper D0 to RST**          |

### Important ESP8266 node notes
- **Deep sleep requires a jumper from `D0` (GPIO16) to `RST`.** Without it the
  node will not wake. Remove the jumper while flashing if uploads fail.
- The MQ-2 uses the single ADC (A0). A0 on a NodeMCU already has an onboard
  divider to ~3.3 V — feed the MQ-2 analog output directly.

---

## 4. System overview

```
   ┌──────────────┐        WiFi (SoftAP)        ┌──────────────────────┐
   │  Sensor Node │  ── HTTP GET /api/data ──►  │   MASTER (ESP8266)    │
   │ MQ-2 + DHT11 │      192.168.4.1            │  OLED + LEDs + Buzzer │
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
