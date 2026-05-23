# Wireless Modular Fire & Smoke Detection Network

## Intelligent Low-Power IoT-Based Safety Monitoring System

---

# Project Overview

The **Wireless Modular Fire & Smoke Detection Network** is a distributed IoT-based safety monitoring system designed to detect smoke, rising temperature, and possible fire hazards in multiple locations using low-power wireless sensor nodes.

The system uses multiple battery-powered ESP32-C2 / ESP32-C3 sensor modules placed in different rooms or areas. These nodes continuously monitor environmental conditions and communicate wirelessly with a central monitoring station.

The project focuses on:

* Low-power embedded system design
* Wireless communication
* Modular sensor architecture
* Real-time monitoring
* API and dashboard integration
* Expandability for future smart safety applications

---

# Objectives

## Main Objectives

* Detect smoke and abnormal temperature conditions
* Wirelessly transmit sensor data to a central station
* Display real-time data on an OLED display and dashboard
* Reduce power consumption using ESP32 deep sleep modes
* Create a modular and scalable monitoring architecture
* Provide a public/private API for external applications
* Implement local alert systems using buzzers

---

# Key Features

## Wireless Communication

* Communication between nodes and server using WiFi/MQTT

## Low Power Operation

* Battery-powered sensor nodes
* Deep sleep implementation
* Efficient power management

## Real-Time Monitoring

* Live sensor data visualization
* Alert notifications
* Node status tracking

## Modular Design

* New sensor modules can be added easily
* Scalable multi-node architecture

## Dashboard & API

* Web dashboard for monitoring
* API access for external systems and applications

## Local Alerts

* Local buzzer activation during danger conditions

---

# System Architecture

```mermaid
graph TD

A[Sensor Node 1] --> D[Central Server]
B[Sensor Node 2] --> D
C[Sensor Node N] --> D

D --> E[OLED Display]
D --> F[Web Dashboard]
D --> G[API Service]
D --> H[Database/Logs]

F --> I[User Devices]
G --> J[External Applications]
```

---

# Working Mechanism

## Step-by-Step Operation

### 1. Sensor Monitoring

Each sensor node continuously monitors:

* Smoke levels
* Temperature
* Battery voltage

---

### 2. Power Optimization

The ESP32 node remains in deep sleep most of the time to conserve battery power.

Workflow:

1. Wake up periodically
2. Read sensors
3. Process values
4. Send data wirelessly
5. Return to deep sleep

---

### 3. Data Transmission

Sensor data is transmitted wirelessly to the central server using:

* WiFi
* MQTT Protocol

---

### 4. Central Processing

The central server:

* Receives sensor data
* Stores logs
* Updates dashboard
* Checks danger thresholds
* Displays status on OLED

---

### 5. Alert Generation

If dangerous conditions are detected:

* Local buzzer activates
* Dashboard warning appears
* OLED display shows alert
* API status changes

---

# Sensor Node Workflow

```mermaid
flowchart TD

A[Wake Up] --> B[Read Smoke Sensor]
B --> C[Read Temperature Sensor]
C --> D[Check Thresholds]

D --> E{Danger Detected?}

E -- Yes --> F[Activate Buzzer]
F --> G[Send Emergency Alert]

E -- No --> H[Send Normal Data]

G --> I[Go To Deep Sleep]
H --> I
```

---

# Communication Architecture

```mermaid
sequenceDiagram

participant Node as Sensor Node
participant Server as Central Server
participant Dashboard as Dashboard/API

Node->>Server: Send Sensor Data
Server->>Dashboard: Update Live Data

Node->>Server: Emergency Alert
Server->>Dashboard: Trigger Warning
Dashboard->>User: Display Notification
```

---

# Hardware Components

## Microcontroller

### Sensor Nodes

* ESP32-C2
  or
* ESP32-C3

### Central Receiver

* ESP32
  or
* Raspberry Pi

---

# Sensors

## Smoke Detection

* MQ-2 Gas Sensor

Used for:

* Smoke detection
* Gas leakage detection

---

## Temperature Sensor

* BME280
  or
* DS18B20

Used for:

* Temperature monitoring
* Environmental sensing

---

# Output Devices

## OLED Display

Used for:

* Real-time status display
* Alert messages
* Node monitoring

---

## Buzzer

Used for:

* Local emergency alerts
* Warning notifications

---

# Power System

## Battery Operation

Each node is battery powered for flexible deployment.

Possible battery types:

* Li-ion battery
* 18650 battery
* LiPo battery

---

# Power Optimization Techniques

## Deep Sleep Mode

ESP32 remains in low-power mode when inactive.

Benefits:

* Lower power consumption
* Longer battery life

---

## Periodic Wake-Up

The node wakes only during:

* Scheduled intervals
* Emergency interrupt events

---

## Battery Voltage Monitoring

Battery level is continuously monitored and sent to the server.

---

# Software Architecture

```mermaid
graph LR

A[Sensor Firmware] --> B[Communication Layer]
B --> C[Central Server]

C --> D[Database]
C --> E[Dashboard]
C --> F[API Service]
```

---

# Dashboard Features

The dashboard will display:

* Live smoke readings
* Temperature values
* Battery percentage
* Online/offline nodes
* Alert history
* Sensor locations
* Emergency status

---

# API System

The system includes an API for:

* Real-time sensor access
* External integrations
* Mobile applications
* Data visualization tools

Example API Response:

```json
{
  "node_id": "Node_01",
  "smoke_level": 320,
  "temperature": 41.5,
  "battery": 82,
  "status": "WARNING"
}
```

---

# Modular Design Concept

The project is designed using a modular architecture.

Future modules can include:

* Flame sensor
* CO2 sensor
* Humidity sensor
* Motion detector
* Gas leakage sensor
* Air quality sensor

This allows easy future expansion without redesigning the entire system.

---

# Safety Logic

## Alert Levels

### Normal

* Safe environmental conditions

### Warning

* Moderate smoke or temperature rise

### Critical

* High smoke concentration and dangerous temperature increase

---

# Node Health Monitoring

Each node periodically sends a heartbeat signal to the server.

Purpose:

* Detect offline nodes
* Ensure system reliability
* Improve monitoring accuracy

---

# Advantages of the System

## Low Power Consumption

Suitable for long-term battery operation.

## Wireless Deployment

Easy installation without extensive wiring.

## Scalable Architecture

Supports multiple sensor nodes.

## Modular Expansion

Easy to add new sensor modules.

## Real-Time Monitoring

Continuous live monitoring and alerts.

## Smart Safety System

Combines smoke and temperature analysis for improved reliability.

---

# Possible Future Improvements

## Mobile Application

Android/iOS monitoring app.

## Cloud Integration

Cloud-based data storage and remote access.

## OTA Updates

Wireless firmware updates for nodes.

## AI-Based Prediction

Analyze patterns to predict fire risks.

## Solar Charging

Solar-powered autonomous nodes.

---

# Applications

This system can be used in:

* Homes
* Offices
* Laboratories
* Factories
* Warehouses
* Smart buildings
* Agricultural storage areas

---

# Conclusion

The Wireless Modular Fire & Smoke Detection Network is a scalable, intelligent, and low-power IoT safety system designed for modern monitoring applications.

The project combines:

* Embedded systems
* Wireless networking
* Sensor integration
* Power optimization
* Real-time monitoring
* Modular software architecture

The system provides an efficient and expandable platform for environmental safety monitoring while maintaining low power consumption and reliable wireless communication.
