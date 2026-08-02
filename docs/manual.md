# Wireless Modular Fire & Smoke Detection Network
## Intelligent Low-Power IoT Safety Monitoring System

**Version:** 1.1 (ESP8266 build)  
**Project Type:** IoT, Embedded Systems, Wireless Sensor Network  
**Target Platform:** ESP8266 (NodeMCU / Wemos D1) Master + ESP32-C3 Sensor Nodes

---

> ### ESP8266 Build Note
>
> This revision targets an **ESP8266 (NodeMCU / Wemos D1 mini)** as the Master /
> Monitoring Station (the original design used an ESP32). To keep the system
> self-contained and easy to demo, the ESP8266 Master runs its **own WiFi Access
> Point** and a small **HTTP/REST API + web dashboard** instead of relying on an
> external MQTT broker and a separate Flask/PC server. Sensor nodes connect to
> the Master's access point and push readings directly over HTTP.
>
> - **No home router, PC, or MQTT broker required.**
> - Master IP: `http://192.168.4.1` (WiFi SSID `FireDetector`).
> - MQTT (Sections 8–9) is retained as an **optional/alternative** architecture
>   for larger deployments — see [Communication Architecture](#9-communication-architecture).
>
> Firmware: [`FireDetectorMaster/`](../FireDetectorMaster) (master) and
> [`FireDetectorNode/`](../FireDetectorNode) (node).
> Wiring: [`docs/wiring.md`](wiring.md).

# Abstract

The Wireless Modular Fire & Smoke Detection Network is a distributed IoT-based safety monitoring system designed to detect smoke, abnormal temperature increases, and potential fire hazards across multiple locations. The system consists of battery-powered wireless sensor nodes that continuously monitor environmental conditions and communicate with a central monitoring station through WiFi and MQTT.

The project emphasizes low-power operation, modular expansion, real-time monitoring, dashboard visualization, API accessibility, and reliable alert generation. The architecture allows additional sensor modules to be integrated without redesigning the entire system.

---

# Table of Contents

1. Introduction
2. Problem Statement
3. Objectives
4. System Overview
5. System Architecture
6. Working Principle
7. Hardware Components
8. Software Stack
9. Communication Architecture
10. Power Optimization
11. Dashboard and API
12. Alert System
13. Modular Design
14. Cost Estimation
15. Future Enhancements
16. Applications
17. Conclusion

---

# 1. Introduction

Fire incidents remain one of the most common causes of property damage and safety risks in homes, offices, warehouses, and industrial environments. Traditional fire alarm systems often rely on wired infrastructure and centralized installations, making deployment expensive and inflexible.

This project introduces a wireless and modular fire monitoring solution using ESP8266 and ESP32 microcontrollers. The Master / Monitoring Station is built on an **ESP8266 (NodeMCU)**, while the sensor nodes use ESP32-C3 (or ESP8266) boards. Multiple sensor nodes can be deployed across different locations to continuously monitor smoke concentration and temperature. Data is transmitted wirelessly to the central monitoring station where users can view real-time information through an OLED display, web dashboard, and API interface.

The system is designed with power efficiency, scalability, and ease of deployment as primary goals.

---

# 2. Problem Statement

Existing fire detection systems often face several limitations:

- High installation costs
- Limited scalability
- Wired infrastructure requirements
- Lack of remote monitoring
- Difficult maintenance and expansion

The objective is to develop a low-cost, battery-powered, wireless monitoring system that provides real-time fire risk monitoring and can be expanded easily.

---

# 3. Objectives

## Primary Objectives

- Detect smoke and temperature anomalies
- Provide real-time wireless monitoring
- Reduce power consumption using deep sleep modes
- Support multiple distributed sensor nodes
- Generate local and remote alerts
- Provide API access for external systems
- Enable modular expansion

## Secondary Objectives

- Humidity monitoring (DHT11)
- Node health monitoring
- Dashboard visualization
- Historical data storage

---

# 4. System Overview

The system consists of:

- 2 Sensor Nodes
- 1 Main Monitoring Station
- MQTT Communication Layer
- Dashboard and API Server

Each sensor node periodically collects environmental data and transmits it to the central station. The central station processes, visualizes, and stores the received information.

---

# 5. System Architecture

**ESP8266 build (HTTP over SoftAP — implemented):**

```mermaid
graph TD

A[Sensor Node 1] -->|HTTP GET /api/data| E
B[Sensor Node 2] -->|HTTP GET /api/data| E

E[ESP8266 Master<br/>WiFi Access Point]

E --> F[OLED Display]
E --> G[Web Dashboard :80]
E --> H[REST API]
E --> L[Status RGB LED + Buzzer]

G --> J[Users / Browser]
H --> K[External Applications]
```

The ESP8266 Master is both the WiFi access point **and** the server: nodes push
readings to it directly over HTTP, and it serves the dashboard at
`http://192.168.4.1`.

**Optional MQTT architecture (for larger / multi-site deployments):**

```mermaid
graph TD

A[Sensor Node 1]
B[Sensor Node 2]

A --> D[MQTT Broker]
B --> D

D --> E[Central Monitoring Station]

E --> F[OLED Display]
E --> G[Web Dashboard]
E --> H[API Service]
E --> I[Database]

G --> J[Users]
H --> K[External Applications]
```

---

# 6. Working Principle

## Sensor Node Workflow

```mermaid
flowchart TD

A[Wake Up] --> B[Read MQ-2 Smoke Sensor]
B --> C[Read DHT11 Temp + Humidity]
C --> D[Scale / validate readings]

D --> E{Danger Condition?}

E -->|Yes| F[Activate Local Buzzer]
F --> G[Send Emergency Alert]

E -->|No| H[Send Normal Data]

G --> I[Return To Sleep]
H --> I
```

## Main Station Workflow

```mermaid
flowchart TD

A[Receive Data]
--> B[Store Data]

B --> C[Update OLED]

C --> D[Update Dashboard]

D --> E[Evaluate Alerts]

E --> F[Display Warning]
```

---

# 7. Hardware Components

## Main Monitoring Station

| Component | Quantity | Pin (NodeMCU / GPIO) |
|------------|----------|----------------------|
| ESP8266 Dev Board (NodeMCU / Wemos D1) | 1 | — |
| OLED Display SSD1306 (I²C, 0x3C) | 1 | SDA D2/GPIO4, SCL D1/GPIO5 |
| Active Buzzer (2-pin, + / –) | 1 | + → D5/GPIO14, – → GND (on/off) |
| RGB LED (4-pin, common cathode) | 1 | R D7/GPIO13, G D0/GPIO16, B D6/GPIO12, common → GND |
| Breadboard | 1 | — |
| Jumper Wires | Several | — |

See [`docs/wiring.md`](wiring.md) for the full wiring diagram.

## Sensor Node (Each)

| Component | Quantity |
|------------|----------|
| ESP32-C3 Super Mini | 1 |
| MQ-2 Smoke Sensor | 1 |
| DHT11 Temp/Humidity Sensor | 1 |
| Active Buzzer | 1 |
| 18650 Battery | 1 |
| Battery Holder | 1 |

## Total Project Hardware

### Microcontrollers
- 1 × ESP8266 (NodeMCU / Wemos D1) Main Station
- 2 × ESP32-C3 Sensor Nodes (ESP8266 also supported)

### Sensors
- 2 × MQ-2 Smoke Sensors
- 2 × DHT11 Temp/Humidity Sensors

### Power
- 2 × 18650 Batteries

---

# 8. Software Stack

## Embedded Software

- Arduino IDE (or PlatformIO)
- **ESP8266 Core** for Arduino (Master) — Boards Manager URL:
  `http://arduino.esp8266.com/stable/package_esp8266com_index.json`
- **ESP32 Core** for Arduino (Sensor Nodes)
- Libraries (install via Library Manager):
  - `Adafruit GFX Library`
  - `Adafruit SSD1306` (master OLED)
  - `DHT sensor library` + `Adafruit Unified Sensor` (nodes)
- Built-in cores provide `ESP8266WebServer` / `WebServer`, `ESP8266HTTPClient` /
  `HTTPClient`, and `Wire` — no MQTT client needed for the ESP8266 build.

## Backend

- Python
- Flask or FastAPI
- Mosquitto MQTT Broker

## Frontend

- HTML
- CSS
- JavaScript

## Database

- SQLite
- PostgreSQL (Optional)

---

# 9. Communication Architecture

## Protocol

**ESP8266 build (implemented): HTTP/REST over the Master's WiFi Access Point.**
Each node performs a single `HTTP GET` to the Master per cycle, carrying its
reading as query parameters, e.g.:

```http
GET http://192.168.4.1/api/data?id=NODE_01&smoke=320&temp=42.5&hum=55
```

The Master replies with the evaluated status (`{"status":"WARNING"}`) so the node
can sound its own buzzer. This needs no broker and no PC — ideal for a portable
demo or a small installation.

**MQTT (optional, for larger deployments)** is retained as an alternative because
it offers:

- Low bandwidth usage
- High reliability
- Lightweight implementation
- Industry-standard IoT architecture

It requires an external broker (e.g. Mosquitto) and is the better choice when
scaling beyond a single access point or integrating with cloud services.

## Data Flow

```mermaid
sequenceDiagram

participant Node
participant Master as ESP8266 Master
participant OLED as OLED/LEDs/Buzzer
participant Browser

Node->>Master: HTTP GET /api/data (smoke, temp, hum)
Master->>Master: Evaluate level (NORMAL/WARNING/CRITICAL)
Master-->>Node: { "status": "WARNING" }
Master->>OLED: Update display + drive alarm
Browser->>Master: GET / (dashboard), /api/nodes, /api/status
Master-->>Browser: Live JSON / HTML
```

---

# 10. Power Optimization

Power efficiency is a major design goal.

## Deep Sleep

Each sensor node enters deep sleep when inactive and wakes on a timer to take
the next reading (`REPORT_INTERVAL_S` in the node's `config.h`).

Benefits:

- Reduced current consumption
- Longer runtime on the 18650 cell
- Lower maintenance requirements

> **ESP8266 nodes:** deep sleep requires a jumper from **D0 (GPIO16) to RST**.
> Remove it while flashing if uploads fail.
> The ESP8266 **Master** does *not* sleep — it must stay awake to serve nodes and
> the dashboard, so it is USB/mains powered.

## Wake-Up Strategy

Nodes wake periodically to:

- Read sensors
- Send data
- Return to sleep

## Humidity Monitoring

The DHT11 reports relative humidity alongside temperature; it is transmitted to
the master with each reading.

Dashboard / OLED display:

- Humidity percentage (%RH)

> **Note:** the node runs from a **replaceable 18650 cell**. There is no charger
> on board and the battery **percentage is not measured** — no ADC voltage
> divider is fitted. A flat cell shows up as an `OFFLINE` node on the master
> after 30 s; fit a fresh cell and the node warms up and rejoins on its own.

---

# 11. Dashboard and API

## Dashboard Features

- Live smoke readings
- Temperature monitoring
- Humidity monitoring
- Node status
- Alert history
- Real-time graphs

## API Features

Example Response

```json
{
  "node_id": "NODE_01",
  "smoke": 320,
  "temperature": 42.5,
  "humidity": 55,
  "status": "WARNING"
}
```

Implemented Endpoints (ESP8266 Master, base `http://192.168.4.1`):

```http
GET /                 # live HTML dashboard
GET /api/status       # overall system summary
GET /api/nodes        # array of all node readings
GET /api/register?id=NODE_01            # register a node
GET /api/data?id=NODE_01&smoke=320&temp=42.5&hum=55   # push a reading
```

`/api/status` example response:

```json
{ "nodes": 2, "online": 2, "level": "WARNING", "uptime": 1234 }
```

`/api/nodes` example response:

```json
{ "nodes": [
  { "id":"NODE_01", "smoke":320, "temperature":42.5, "humidity":55,
    "status":"WARNING", "online":true, "age":3 }
] }
```

---

# 12. Alert System

## Alert Levels

### Normal

- Smoke below threshold
- Normal temperature

### Warning

- Elevated smoke levels
- Rising temperature

### Critical

- High smoke concentration
- Dangerous temperature increase

## Local Alert

Each node includes a buzzer.

Benefits:

- Immediate local notification
- Independent of network availability

---

# 13. Modular Design

The project follows a modular architecture.

Future modules can include:

- Flame Detection Module
- CO₂ Monitoring Module
- Humidity Monitoring Module
- Motion Detection Module
- Air Quality Module
- Gas Leak Detection Module

The software architecture allows new modules to be added with minimal modifications.

---

# 14. Estimated Cost

| Component | Approx. Quantity |
|------------|----------|
| ESP8266 Main Board (NodeMCU) | 1 |
| ESP32-C3 Nodes | 2 |
| MQ-2 Sensors | 2 |
| DHT11 Sensors | 2 |
| OLED Display | 1 |
| Batteries | 2 |
| Battery Holders | 2 |
| Miscellaneous Components | Various |

Expected cost depends on supplier and region.

---

# 15. Future Enhancements

## Mobile Application

Android and iOS support.

## OTA Updates

Remote firmware updates without USB.

## Cloud Integration

Remote monitoring from anywhere.

## AI-Based Risk Prediction

Use historical sensor data to predict potential fire risks.

## Solar Charging

Autonomous long-term deployment.

## LoRa Communication

Long-range operation for industrial and agricultural environments.

---

# 16. Applications

This system can be deployed in:

- Homes
- Offices
- Factories
- Laboratories
- Warehouses
- Server Rooms
- Agricultural Storage Facilities
- Smart Buildings

---

# 17. Conclusion

The Wireless Modular Fire & Smoke Detection Network provides a scalable, low-power, and intelligent safety monitoring solution using ESP8266/ESP32 microcontrollers and wireless communication.

The project combines:

- Embedded Systems
- IoT Networking
- Power Optimization
- Real-Time Monitoring
- API Integration
- Modular Design

Its flexible architecture allows future expansion while maintaining reliability and low operational costs, making it suitable for both academic projects and real-world deployment.
