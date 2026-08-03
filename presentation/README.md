# Presentation — Wireless Modular Fire & Smoke Detection Network

An animated, self-contained HTML slide deck. 28 slides, ~12 minutes.

## Running it

Double-click **`index.html`**. It opens in any modern browser (Chrome, Edge, Firefox)
and works with **no internet connection** — every image is stored in `assets/img/`.

Press **F** for fullscreen, then present.

> Keep the whole `presentation/` folder together. Moving `index.html` on its own
> will break the styling and images.

## Controls

| Key | Action |
|-----|--------|
| `→` `Space` `PgDn` | Next slide |
| `←` `PgUp` | Previous slide |
| `Home` / `End` | First / last slide |
| `O` | Slide overview grid — click any slide to jump |
| `F` | Toggle fullscreen |
| `?` | Show the controls panel |
| `Esc` | Close overview / help |

Clicking the left ~quarter of the screen goes back, anywhere else goes forward.
Swipe works on a touchscreen. The URL carries the slide number (`#14`), so you can
reload straight back to where you were.

## Before you present

**Put your names on the title slide.** In `index.html`, find the line marked:

```
<!-- ▼▼ EDIT THIS LINE WITH YOUR NAMES ▼▼ -->
```

and replace the name on the line below it. Separate multiple names with `&middot;`
or `<br>`.

Also worth doing:

- Check the deck on the actual projector beforehand. The slides are a fixed
  1600×900 canvas scaled to fit, so any 16:9 output is pixel-identical — but a
  4:3 projector will letterbox.
- Slides 23 and 24 (dashboard and OLED) run a **live 40-second simulation** that
  escalates NODE_01 from NORMAL → WARNING → CRITICAL and back. If you want to
  show a specific state, wait a few seconds rather than clicking anything.

## What's on each slide

| # | Slide | Notes |
|---|-------|-------|
| 1 | Title | Ember particle animation |
| 2 | Agenda | |
| 3 | Part 1 — The Problem | Section divider |
| 4 | Why existing systems fall short | |
| 5 | Our approach | |
| 6 | Objectives | |
| 7 | Part 2 — Architecture | Section divider |
| 8 | Topology | **Animated** — packets travel node → master → outputs |
| 9 | Path of one reading | **Animated** — sequence diagram draws itself |
| 10 | Master hardware | Full pin map |
| 11 | Sensor node hardware | Full pin map |
| 12 | Inside the MQ-2 | Cutaway + SnO₂ surface chemistry + the divider the ADC reads |
| 13 | Inside the DHT11 | RH element, NTC, on-die MCU + the 40-bit single-wire frame |
| 14 | Bill of materials | Component photos |
| 15 | Master circuit | **Animated** — wiring draws itself, colour-coded |
| 16 | Node circuit | **Animated** — wiring draws itself, colour-coded |
| 17 | Part 3 — Firmware | Section divider |
| 18 | Firmware architecture | Module map for both sketches |
| 19 | Node lifecycle | **Animated** — marker orbits the wake/sleep loop |
| 20 | Thresholds | **Live** — gauges track the simulation |
| 21 | Alert system | **Live** — buzzer cadence strips |
| 22 | REST API | All five endpoints + sample JSON |
| 23 | Web dashboard | **Live** — working replica of the real dashboard |
| 24 | OLED display | **Live** — true 1-bit 128×64 render of all three screens |
| 25 | Power & deep sleep | Current profile + runtime estimates + battery-swap maintenance |
| 26 | Results & limitations | |
| 27 | Future scope | |
| 28 | Conclusion | |

## Accuracy notes

Everything technical is taken from the firmware in this repository — pin numbers,
thresholds (smoke 300/600, temp 45/60 °C), the 30 s offline timeout, `MAX_NODES = 10`,
the 20 s report interval, the buzzer cadences (200/1800 ms and 400/200 ms) and the
three OLED screens.

Two things are **estimates, and labelled as such on slide 25**: the battery runtime
figures and the ~4 s wake window. They are calculated from datasheet currents, not
measured on the bench. If you measure real values before the presentation, edit them
into slide 25.

## Files

```
presentation/
├── index.html          all 28 slides
├── assets/
│   ├── css/deck.css    visual system
│   ├── js/deck.js      navigation + the live simulations
│   └── img/            14 photos, all CC-licensed, all local
└── README.md
```

Photos are Creative Commons / public-domain, sourced from Wikimedia Commons and
Openverse (Flickr). Added for this revision:

| File | Subject | Source | Licence |
|------|---------|--------|---------|
| `comp_mq2.jpg` | MQ-2 gas sensor | SparkFun via Flickr | CC BY 2.0 |
| `comp_oled.jpg` | 0.96" 128×64 SSD1306 OLED | Adafruit via Flickr | CC BY-NC-SA 2.0 |
| `comp_buzzer.jpg` | 5 V active buzzer | SparkFun via Flickr | CC BY-NC-SA 2.0 |
| `mq2_internal.jpg` | Exposed MQ-2 sensing element | [Last Minute Engineers](https://lastminuteengineers.com/mq2-gas-senser-arduino-tutorial/) | Source attribution retained |
| `dht11_internal.jpg` | DHT11 module with cover removed | [Circuit Basics](https://www.circuitbasics.com/how-to-set-up-the-dht11-humidity-sensor-on-an-arduino/) | Source attribution retained |

The sensor internals on slides 12 and 13 are hand-drawn SVG, not photographs —
they scale cleanly on a projector and carry no licence obligation.
