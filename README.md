# Wireless Modular Fire & Smoke Detection Network

A self-contained, low-power IoT fire/smoke monitoring system.

- **Master / Monitoring Station** — `ESP8266` (NodeMCU / Wemos D1 mini). Runs its
  own WiFi access point, an HTTP REST API, a live web dashboard, an OLED display,
  and an RGB status LED + active buzzer.
- **Sensor Nodes** — `ESP32-C3 Super Mini` (or ESP8266). Read MQ-2 smoke + DHT11
  temperature/humidity, push readings to the master over WiFi, then deep sleep.
  A node carries a buzzer and nothing else to look at — no status LED, no charger.
  Its 18650 is a **replaceable** cell: when it goes flat the master shows the node
  `OFFLINE`, and a fresh cell brings it back on its own.

No router, PC, or MQTT broker is required — the master **is** the server.

```
Sensor Node ──WiFi──► ESP8266 Master (AP 192.168.4.1) ──► OLED + RGB LED + Buzzer + Web Dashboard
```

## Repository layout

| Path | What |
|------|------|
| [`FireDetectorMaster/`](FireDetectorMaster) | Master firmware (ESP8266) |
| [`FireDetectorNode/`](FireDetectorNode) | Sensor node firmware (ESP32-C3 / ESP8266) |
| [`SmokeCalibration/`](SmokeCalibration) | MQ-2 calibration sketch (run once per node) |
| [`MQ2Read/`](MQ2Read) | Minimal MQ-2 read-and-print sketch |
| [`test/`](test) | Bare MQ-2 + DHT11 wiring test sketch |
| [`docs/manual.md`](docs/manual.md) | Full project manual |
| [`docs/wiring.md`](docs/wiring.md) | Wiring diagrams & pin maps |
| [`docs/calibration.md`](docs/calibration.md) | MQ-2 calibration procedure |

## Quick start

### 1. Arduino IDE setup
- Install **ESP8266** and **ESP32** board cores (Boards Manager).
  - ESP8266 URL: `http://arduino.esp8266.com/stable/package_esp8266com_index.json`
- Install libraries (Library Manager):
  `Adafruit GFX Library`, `Adafruit SSD1306` (master OLED),
  `DHT sensor library` + `Adafruit Unified Sensor` (node DHT11).

### 2. Flash the Master
- Open [`FireDetectorMaster/FireDetectorMaster.ino`](FireDetectorMaster/FireDetectorMaster.ino).
- Select board **NodeMCU 1.0 (ESP-12E)** (or your ESP8266), upload.
- After boot the serial monitor (115200) prints the AP IP (`192.168.4.1`).

### 3. Calibrate each Node's MQ-2
- Upload [`SmokeCalibration/SmokeCalibration.ino`](SmokeCalibration/SmokeCalibration.ino)
  to the node board, open Serial Monitor at 115200, follow the prompts, and hold
  a lighter to the sensor when asked.
- Paste the `SMOKE_BASELINE` / `SMOKE_SPAN` it prints into the node's `config.h`.
- Full procedure: [`docs/calibration.md`](docs/calibration.md).

### 4. Flash each Node
- Open [`FireDetectorNode/FireDetectorNode.ino`](FireDetectorNode/FireDetectorNode.ino).
- Edit `config.h`: set a unique `NODE_ID` (`NODE_01`, `NODE_02`, …).
- Select your node board (**ESP32C3 Dev Module** or NodeMCU) and upload.
  - *ESP8266 nodes:* jumper **D0→RST** for deep-sleep wake (remove while flashing).

### 5. View it
- On a phone/laptop, join WiFi **`FireDetector`** (password `12345678`).
- Open **http://192.168.4.1** for the live dashboard.

## Configuration

All pins, thresholds and credentials live in the `config.h` of each sketch.
Defaults — smoke (0–1000 calibrated index): warn ≥ 300, critical ≥ 600;
temperature: warn ≥ 45 °C, critical ≥ 60 °C; node marked offline after 30 s.

The smoke value a node sends is **not** the raw ADC reading — it is normalised
against that node's own clean-air baseline (`SMOKE_BASELINE` / `SMOKE_SPAN`), so
0 means "clean air here" and the master's thresholds mean the same thing on
every node. See [`docs/calibration.md`](docs/calibration.md).

See [`docs/wiring.md`](docs/wiring.md) for exact pin connections.
