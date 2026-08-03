# Explainer — what this presentation is saying, in plain words

A read-through of the deck for anyone presenting it (or revising the night before).
One block per slide: **what's on screen**, and **what to say**.

For keys, controls and file layout, see [README.md](README.md).

---

## The whole project in five sentences

1. A normal smoke alarm protects **one room** and tells **nobody** who isn't standing in it.
2. So we split the job in two: cheap **sensor nodes** in each room, and **one master board** that collects everything.
3. Each node wakes on a timer, reads smoke + temperature, sends the numbers over WiFi, and goes back to sleep to save battery.
4. The master **is** the WiFi network, the database, the API and the web dashboard — all on one ESP8266. No router, no PC, no cloud.
5. If anything crosses a threshold, the master lights up + buzzes, and the node in the burning room buzzes on its own even if the master is dead.

**One-line pitch:** *"A fire alarm network you can deploy in an afternoon — adding a room costs one board and one edited line of config."*

---

## Part 1 — The Problem (slides 3–6)

### 4 · Why existing systems fall short
Five weaknesses of conventional detectors: **wiring cost** dominates the install, **poor scalability** (a new room means re-running the loop), **no remote visibility**, **closed systems** with no API, and **silent failures** — a dead sensor looks identical to a quiet one.

> Say: the sensor is the cheap part. Everything around it is the expensive part.

### 5 · Our approach
Every room becomes a node; one board becomes the entire server. Three numbers on screen:
- **0** pieces of external infrastructure — the ESP8266 hosts its own access point at `192.168.4.1`
- **20 s** report interval concept — wake, report, sleep
- **10** nodes per master (`MAX_NODES`)

### 6 · Objectives
Six goals: detect smoke + heat, monitor many locations live, cut power with deep sleep, alarm both locally and centrally, expose an API, stay modular. Everything later in the deck traces back to one of these.

---

## Part 2 — System Architecture (slides 7–9)

### 8 · Topology *(animated)*
Packets fly from nodes → master → outputs. The point: the classic IoT stack is normally four boxes (sensor → router → broker → cloud). Here it **collapses into one microcontroller**.

### 9 · Path of one reading *(animated)*
A sequence diagram that draws itself, following a single measurement: node reads → node checks it locally → node joins the AP → `GET /api/data?...` → master stores it, re-evaluates the worst level, drives OLED/LED/buzzer → master replies with its verdict → node sleeps.

> This slide is the spine of the talk. If you only explain one diagram well, make it this one.

---

## Part 3 — Hardware (slides 10–17)

### 11 · Master — "mains powered, never sleeps"
ESP8266 NodeMCU. OLED on I²C (D2/D1, address `0x3C`), RGB LED on D0/D6/D7, active buzzer on **D5**, powered by USB.
Detail worth mentioning: D8/GPIO15 was tried for the buzzer first and wouldn't drive it reliably — hence D5. That's a real debugging story, examiners like those.

### 12 · Node — "battery powered, mostly asleep"
ESP32-C3 Super Mini. MQ-2 on GPIO1 (**needs 5 V** — the heater won't run on 3V3), DHT11 on GPIO4 with a 10 kΩ pull-up, buzzer on GPIO3, one 18650 cell.
Why ESP32-C3 and not ESP8266 for the node: its deep sleep works **without external wiring**. An ESP8266 needs a physical D0 → RST jumper, and that jumper must be pulled before every upload.

### 13 · How the MQ-2 works
Smoke changes **electrical resistance**, not light. A heated tin-dioxide (SnO₂) surface has oxygen bound to it; combustion gases react with that oxygen, release electrons, and resistance drops. The sensor is one half of a voltage divider — the ADC just reads that voltage.
Three consequences we designed around: it needs a warm-up, it responds to *any* combustible gas (not only smoke), and absolute ppm needs calibration — so we use **relative thresholds**, not ppm.

### 14 · How the DHT11 works
A humidity-sensitive capacitive element plus an NTC thermistor, with a small MCU on-die that does the conversion. It answers on one wire with a **40-bit frame**: 5 bytes = RH integer, RH decimal, temp integer, temp decimal, **checksum** — the last byte is the audit that the other four arrived intact.

### 15 · Bill of materials
Everything for 1 master + 1 node, with photos.

### 16–17 · Circuits *(animated)*
The wiring draws itself, colour-coded by function. Let the animation finish before you talk over it.

---

## Part 4 — Firmware & Logic (slides 18–22)

### 19 · Firmware architecture
**Master** is split by concern: `config.h` (the one file you edit), `wifi_manager`, `node_manager`, `web_server`, `oled_manager`, `alert_manager`. Its `loop()` is four non-blocking calls — every module times itself with `millis()` so the HTTP server is never starved.

**Node has no `loop()`.** Deep sleep on these chips is not a pause, it is a **reset** — the chip wakes with fresh RAM and re-enters `setup()` from the top. So the whole read → send → sleep cycle lives in `setup()`.

Also on this slide: one sketch, two architectures. `#if defined(ESP32)` picks the pin map and ADC width; readings are normalised to **0–1000** before transmission, so the master never has to know which board sent them.

### 20 · Node lifecycle *(animated)*
Five steps around a loop: **WAKE → READ → LOCAL CHECK → TRANSMIT → DEEP SLEEP**.
The thing to point at is **step 3 before step 4**: the node sounds its own alarm *before* the radio even comes up.

### 21 · Thresholds *(live gauges)*
Two sensors, three states:

| | WARNING | CRITICAL |
|---|---|---|
| Smoke (0–1000 scale) | ≥ 300 | ≥ 600 |
| Temperature | ≥ 45 °C | ≥ 60 °C |

Two design decisions to state out loud:
- **It's an OR, deliberately.** A smouldering fire makes smoke long before heat; a flash fire does the reverse. Requiring both would miss both.
- **The master reports the worst case.** `worstLevel()` scans all *online* nodes and returns the highest. Offline nodes are skipped so a dead battery can't mask a live alert.

### 22 · Alert system *(live)*
**Colour says what, rhythm says how urgent.** NORMAL = green, silent. WARNING = yellow, 200 ms on / 1800 ms off (a slow chirp). CRITICAL = red, 400 ms / 200 ms (near-continuous) plus a full-screen `!! FIRE` banner on the OLED.
Cadence is driven by `millis()` comparisons, never `delay()` — so the web server keeps answering while the alarm sounds.
The exception: on the node, `delay()` **is** used for the local alarm, because a sleeping node has nothing else to do and 2.5 s of siren before transmitting is the correct priority.

---

## Part 5 — Interfaces (slides 23–26)

### 24 · REST API
Base URL `http://192.168.4.1`. Five plain `GET` routes — no JSON encoder and no POST body needed on the node:

| Route | Does |
|---|---|
| `/` | the HTML dashboard |
| `/api/status` | summary — node count, online count, worst level, uptime |
| `/api/nodes` | every node's latest reading + age |
| `/api/register?id=NODE_01` | claim a slot in the node table |
| `/api/data?id=&smoke=&temp=&hum=` | push one reading, get the master's verdict back |

Unknown IDs are auto-registered on first `/api/data`, so a new node is genuinely plug-and-play; the master returns `507` once the table is full.
**Why an API at all:** the dashboard is just one client. A building-management system or a Python script can consume the same endpoints with zero firmware change.

### 25 · Web dashboard *(live replica)*
Join the `FireDetector` WiFi, open `192.168.4.1` — that is the entire setup procedure. Zero install, no app, no account. It polls every 3 s (two `fetch()` calls in a `Promise.all`), colour-codes each node card, shows **age** so a silent node looks silent, and flashes the critical banner with a pure CSS animation.
The engineering detail: the ESP8266 has only ~40 KB of usable heap, so the page lives in flash as a `PROGMEM` literal and is streamed with `send_P()` — it never occupies RAM.

### 26 · OLED display *(live, true 1-bit render)*
128 × 64 px, three screens rotating every 4 s: **system summary**, **per-node detail**, **alert banner**. The system is readable from across the room with nothing connected to it.

---

## Part 6 — Results & Road Ahead (slides 27–31)

### 28 · Power & deep sleep
The headline: **deep sleep makes the node last about 3.5× longer.**
Roughly 4 s awake to read + report, then ~10 s with the processor and radio off.

| Configuration | Avg draw | Runtime on a 2500 mAh cell |
|---|---|---|
| Always awake | ≈ 80 mA | ≈ 31 h |
| With deep sleep | ≈ 23 mA | ≈ 4.5 days |

**These are estimates from datasheet currents, not bench measurements — the slide says so, and so should you.**
Maintenance is one action: a node stuck OFFLINE just needs its 18650 swapped; on the next wake it cold-boots, reconnects and rejoins automatically.

### 29 · Results & next improvements
What works: self-hosted AP + dashboard with no infrastructure; auto-registration; non-blocking three-level alerting across OLED/LED/buzzer; local alarm with the master off; OFFLINE flagged after 30 s instead of showing stale data; the same node sketch compiles unmodified for ESP32-C3 and ESP8266.
Next: battery telemetry, longer range, stored history, lower sensor power.

### 30 · Future scope
Duty-cycle the MQ-2 heater with a MOSFET (**the single biggest battery win left**), an external AP for bigger buildings, OTA updates, SPIFFS/SD + MQTT for history and off-site alerts, and an AI model over the history for earlier warnings.

### 31 · Conclusion
Two microcontrollers, two sensors, ~1000 lines of C++ → a wireless, battery-powered, API-accessible fire detection network with nothing behind it. Deployable in homes, offices, labs, server rooms, warehouses, factories, agri storage. Five disciplines in one project: embedded, IoT, power, web, API.
Close with the live demo: **join `FireDetector` → open `192.168.4.1`**.

---

## Likely questions, and short answers

| Question | Answer |
|---|---|
| Why not use the ppm value from the MQ-2? | Absolute ppm needs per-unit calibration against a reference gas. Relative thresholds are stable and enough for a *change* detector. |
| What if the master dies? | The node evaluates its own thresholds before the radio comes up and buzzes locally. Network failure degrades the system, it doesn't silence it. |
| Why WiFi and not LoRa / Zigbee? | Range is the tradeoff we accepted for zero extra hardware and a browser-accessible dashboard. LoRa is on the future-scope slide. |
| Why is the smoke value 0–1000? | The ESP8266 ADC is 10-bit and the ESP32-C3 is 12-bit. Normalising on the node means the master's thresholds work regardless of the sender. |
| How does the master know a node died? | No reading for 30 s → marked OFFLINE. Offline nodes are excluded from `worstLevel()`. |
| Why GET for pushing data? | It keeps the node code to a single URL string — no JSON encoder, no POST body, less RAM and less flash. |

---

## Two things that are currently inconsistent

Worth fixing before you present, or at least knowing about if someone reads carefully:

1. **The report interval.** `FireDetectorNode/config.h` sets `REPORT_INTERVAL_S = 10`. Slide 28 (Power) matches that — ~4 s awake, ~10 s asleep. But **slide 20 (Node lifecycle) still says a 20-second cycle with 16 s of sleep**, and slide 5 shows "20 s". Pick one number and make all three agree.
2. **[README.md](README.md)'s slide table is stale** — it lists 28 slides in the old order. The deck now has **31 slides in 6 parts** (the MQ-2 and DHT11 each got a full mechanism slide, and Interfaces became its own part).
