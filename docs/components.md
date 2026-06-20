# Components List (Bill of Materials)

Full parts list for **1 Master + 1 Slave (sensor node)** — the minimum to build
and demo the Fire & Smoke Detection Network.

> **Microcontrollers are flexible.** Both the firmware sketches build on
> **ESP8266**, **ESP32**, or **ESP32-C3**. Pick whatever you have — see the
> options table below. Everything else stays the same.

---

## 0. Microcontroller options (pick one per board)

| Board option | Use as | Notes |
|--------------|--------|-------|
| ESP8266 NodeMCU / Wemos D1 mini | Master ✅ or Slave | Cheapest, easy USB. Only 1 ADC. |
| ESP32 DevKit | Master or Slave | Most pins/ADC, but bigger. |
| ESP32-C3 Super Mini | Slave ✅ (recommended) or Master | Tiny, low power — ideal for battery node. |

You need **2 boards total** — one for the Master, one for the Slave. They can be
the same type or mixed (e.g. ESP8266 master + ESP32-C3 slave).

---

## 1. Master / Monitoring Station

| # | Component | Qty | Notes |
|---|-----------|-----|-------|
| 1 | Microcontroller board (ESP8266 / ESP32 / ESP32-C3) | 1 | the "master" |
| 2 | OLED display SSD1306 0.96" I²C | 1 | address 0x3C |
| 3 | Active buzzer (2-pin, + / –) | 1 | on/off alarm — driven by digitalWrite on D5 |
| 4 | RGB LED (4-pin, common cathode) | 1 | one LED shows green / yellow / red |
| 5 | Resistor 220 Ω | 3 | one per RGB colour leg (R, G, B) |
| 6 | Breadboard (half-size) | 1 | |
| 7 | Jumper wires (M–M / M–F) | ~15 | |
| 8 | USB cable + 5 V supply (phone charger / power bank) | 1 | master stays powered, no battery |

---

## 2. Slave / Sensor Node

| # | Component | Qty | Notes |
|---|-----------|-----|-------|
| 1 | Microcontroller board (ESP32-C3 / ESP8266 / ESP32) | 1 | the "slave" |
| 2 | MQ-2 smoke / gas sensor module | 1 | needs ~5 V heater |
| 3 | DHT11 temperature/humidity sensor | 1 | single-wire digital; 3-pin module has built-in pull-up |
| 4 | Active buzzer (3-pin module) | 1 | local alarm |
| 5 | LED (any colour) | 1 | status / alarm indicator |
| 6 | Resistor 220 Ω | 1 | for the LED |
| 7 | 18650 Li-ion cell | 1 | battery power |
| 8 | 18650 battery holder | 1 | |
| 9 | TP4056 charging module (with protection) | 1 | USB charging |
| 10 | Power switch (slide / toggle) | 1 | on/off |
| 11 | Breadboard (mini) | 1 | |
| 12 | Jumper wires (M–M / M–F) | ~12 | |

### Optional (recommended) for the slave

| Component | Qty | Why |
|-----------|-----|-----|
| MT3608 boost converter → 5 V | 1 | reliable MQ-2 heater supply from the 3.7 V cell |

---

## 3. Shared / consumables (have on hand)

| Component | Qty | Notes |
|-----------|-----|-------|
| USB data cable (micro-USB or USB-C to match boards) | 1–2 | for flashing firmware |
| Extra jumper wires | a few | spares |
| Multimeter | 1 | optional, for debugging |

---

## 4. Quick total (1 master + 1 slave)

| Item | Total Qty |
|------|-----------|
| Microcontroller boards | **2** |
| OLED SSD1306 | 1 |
| MQ-2 smoke sensor | 1 |
| DHT11 sensor | 1 |
| Active buzzer (master) | 1 |
| Active buzzer (slave) | 1 |
| RGB LED (master) | 1 |
| LEDs (slave) | 1 |
| Resistor 220 Ω | 4 (3 master RGB legs + 1 slave) |
| 18650 cell + holder | 1 + 1 |
| TP4056 module | 1 |
| Power switch | 1 |
| Breadboard | 2 |
| Jumper wires | ~30 |
| 5 V supply / power bank | 1 |

---

### Notes
- **MQ-2 needs ~5 V** for its heater. Power it from USB 5 V while testing, or add
  the MT3608 boost converter for battery operation.
- **LEDs** always go through a 220 Ω resistor (long leg → resistor → GPIO).
- **OLED** is I²C, address `0x3C` (a few boards are `0x3D`).
- The node is **battery powered and rechargeable** (18650 + TP4056) but does
  **not** report battery percentage — no voltage divider is used.
- On **ESP8266 slaves**, deep sleep needs a **D0 → RST** jumper. ESP32/ESP32-C3
  don't have this limit.
- Pin connections for every part: see [`wiring.md`](wiring.md).
