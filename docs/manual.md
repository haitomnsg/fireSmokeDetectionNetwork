# Wireless Modular Fire & Smoke Detection Network
## Intelligent Low-Power IoT Safety Monitoring System

**Version:** 1.0  
**Project Type:** IoT, Embedded Systems, Wireless Sensor Network  
**Target Platform:** ESP32-C3 / ESP32-C2 + ESP32 Gateway

---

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

This project introduces a wireless and modular fire monitoring solution using ESP32 microcontrollers. Multiple sensor nodes can be deployed across different locations to continuously monitor smoke concentration and temperature. Data is transmitted wirelessly to a central monitoring station where users can view real-time information through an OLED display, web dashboard, and API interface.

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

- Battery health monitoring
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

A[Wake Up] --> B[Read Smoke Sensor]
B --> C[Read Temperature Sensor]
C --> D[Read Battery Voltage]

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

| Component | Quantity |
|------------|----------|
| ESP32 Dev Board | 1 |
| OLED Display SSD1306 | 1 |
| Active Buzzer | 1 |
| LEDs | 3 |
| Resistors | 3 |
| Breadboard | 1 |
| Jumper Wires | Several |

## Sensor Node (Each)

| Component | Quantity |
|------------|----------|
| ESP32-C3 Super Mini | 1 |
| MQ-2 Smoke Sensor | 1 |
| BME280 Temperature Sensor | 1 |
| Active Buzzer | 1 |
| LED | 1 |
| 18650 Battery | 1 |
| Battery Holder | 1 |
| TP4056 Charging Module | 1 |
| Power Switch | 1 |

## Total Project Hardware

### Microcontrollers
- 1 × ESP32 Main Station
- 2 × ESP32-C3 Sensor Nodes

### Sensors
- 2 × MQ-2 Smoke Sensors
- 2 × BME280 Sensors

### Power
- 2 × 18650 Batteries
- 2 × TP4056 Modules

---

# 8. Software Stack

## Embedded Software

- Arduino IDE
- PlatformIO (Optional)
- ESP32 Framework
- MQTT Client Libraries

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

MQTT is selected as the primary communication protocol because it offers:

- Low bandwidth usage
- High reliability
- Lightweight implementation
- Industry-standard IoT architecture

## Data Flow

```mermaid
sequenceDiagram

participant Node
participant Broker
participant Server
participant Dashboard

Node->>Broker: Publish Sensor Data
Broker->>Server: Forward Data
Server->>Dashboard: Update UI

Node->>Broker: Emergency Alert
Broker->>Server: Alert Event
Server->>Dashboard: Warning Notification
```

---

# 10. Power Optimization

Power efficiency is a major design goal.

## Deep Sleep

The ESP32 remains in deep sleep when inactive.

Benefits:

- Reduced current consumption
- Increased battery life
- Lower maintenance requirements

## Wake-Up Strategy

Nodes wake periodically to:

- Read sensors
- Send data
- Return to sleep

## Battery Monitoring

Battery voltage is measured and transmitted to the server.

Dashboard displays:

- Battery percentage
- Low battery warnings

---

# 11. Dashboard and API

## Dashboard Features

- Live smoke readings
- Temperature monitoring
- Battery percentage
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
  "battery": 78,
  "status": "WARNING"
}
```

Potential Endpoints:

```http
GET /nodes
GET /alerts
GET /node/{id}
GET /history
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
| ESP32 Main Board | 1 |
| ESP32-C3 Nodes | 2 |
| MQ-2 Sensors | 2 |
| BME280 Sensors | 2 |
| OLED Display | 1 |
| Batteries | 2 |
| Charging Modules | 2 |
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

The Wireless Modular Fire & Smoke Detection Network provides a scalable, low-power, and intelligent safety monitoring solution using ESP32 microcontrollers and wireless communication.

The project combines:

- Embedded Systems
- IoT Networking
- Power Optimization
- Real-Time Monitoring
- API Integration
- Modular Design

Its flexible architecture allows future expansion while maintaining reliability and low operational costs, making it suitable for both academic projects and real-world deployment.
