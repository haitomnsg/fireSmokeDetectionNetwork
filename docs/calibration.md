# MQ-2 Calibration Guide

Goal: **a lighter held near the node raises an alarm, and nothing else does.**

Out of the box an MQ-2 gives you a raw voltage that means nothing on its own —
two sensors from the same bag can rest at completely different levels, and the
same sensor drifts with temperature, humidity and supply voltage. So we don't
compare the raw value to a fixed threshold. We measure **this** sensor in clean
air, measure it again with a lighter, and store the two numbers the firmware
needs to turn raw readings into a normalised **0–1000 smoke index**:

```
index = (scaled_reading - SMOKE_BASELINE) / SMOKE_SPAN * 1000
```

| Reading                | Index | Level    |
|------------------------|-------|----------|
| clean air              | ~0    | NORMAL   |
| something smells wrong | 300+  | WARNING  |
| lighter / real smoke   | 600+  | CRITICAL |

Because every node normalises its own reading, the master keeps one set of
thresholds (`SMOKE_WARN 300`, `SMOKE_CRIT 600`) for the whole network.

---

## 1. Before you start

- Flash the **node board itself** (the one with the MQ-2 on it), not the master.
- MQ-2 heater on **5 V** — at 3.3 V it barely responds. The sensor should feel
  slightly warm after a minute.
- **A brand-new MQ-2 needs a long burn-in.** 24 h powered is the datasheet
  advice; at minimum leave it on for 20–30 minutes before you trust a
  calibration. A sensor calibrated cold will drift out of calibration.
- ⚠️ If your MQ-2 module is powered at 5 V, its `AO` output can also swing to
  ~5 V, which is over the ESP32-C3's 3.3 V ADC limit. If your board tolerates
  it you'll see readings pinned near full scale; add a divider (e.g. 10 kΩ /
  20 kΩ from AO to GND, tap into GPIO1) if the baseline sits above ~700.
  A NodeMCU's `A0` already has a divider — feed it directly.
- Do the calibration **where the node will live**, at roughly the temperature
  it will run at.

---

## 2. Run the calibration sketch

1. Open `SmokeCalibration/SmokeCalibration.ino` in the Arduino IDE.
2. Select the node's board and port, upload.
3. Open **Serial Monitor at 115200 baud**.

The sketch runs itself in order:

**Warm-up (90 s)** — leave the air alone. Press any key to skip if the sensor
has already been powered for a while.

**Baseline (30 s)** — still leave the air alone. Don't breathe on the sensor,
don't wave your hand over it. It prints:

```
clean air: mean=293.6  min=283.5  max=299.9  sd=4.75
noise band (incl. 15 drift margin) = 29.2
```

`mean` is where the sensor rests. The noise band is how far clean air realistically
wanders above that, plus a margin for slow drift.

**Live mode** — a line every half second:

```
raw=1165  scaled= 284.5  index=   0 [..........] NORMAL    peak=0
```

**Lighter test** — press `t`, then within the 20-second window hold the lighter
**5–10 cm from the sensor mesh** and press the gas lever *without lighting it*.
Raw butane is the strongest signal the MQ-2 will see and is exactly the "gas
leak" case the sensor is built for. Lighting it works too — hold it to the side
so the hot gases drift across the mesh.

> Never put the flame directly on the sensor. The mesh is there to stop flame
> propagation, and the heater doesn't need help.

You'll see the numbers climb:

```
  scaled= 285.0   delta=  +1.4   peak= 285.0
  scaled= 434.4   delta=+140.8   peak= 434.4
  scaled= 619.3   delta=+325.7   peak= 619.3
  scaled= 702.8   delta=+409.2   peak= 702.8
peak this run = 702.8  (+409.2 above baseline)
```

**Report** — let the sensor settle ~30 s (MQ-2 rises fast and falls slowly),
then press `p`:

```
Paste these two lines into FireDetectorNode/config.h:

    #define SMOKE_BASELINE     294
    #define SMOKE_SPAN         409

VERDICT: PASS - lighter = CRITICAL, clean air = NORMAL.
```

### Commands

| Key | Action                                     |
|-----|--------------------------------------------|
| `b` | re-take the clean-air baseline             |
| `t` | lighter test (records the peak)            |
| `p` | print report + the config lines            |
| `z` | forget the recorded peak                   |
| `h` | help                                       |

You can repeat `t` as often as you like — the **most recent** run is the one the
report uses, so if a test went badly just run it again.

---

## 3. Apply the numbers

Paste the two lines into [`FireDetectorNode/config.h`](../FireDetectorNode/config.h):

```c
#define SMOKE_BASELINE     294               // <-- from the calibration sketch
#define SMOKE_SPAN         409               // <-- from the calibration sketch
```

Then flash `FireDetectorNode` to that node.

### Timing matters as much as the thresholds

A lighter only holds the sensor above the alarm line for **about 10 seconds**, so
a node that sleeps for 20 s can doze straight through it. Two settings in the
same `config.h` deal with that:

```c
#define REPORT_INTERVAL_S  10      // deep sleep between reports
#define SMOKE_WATCH_MS     2000    // watch the MQ-2 this long, report the peak
```

`REPORT_INTERVAL_S` 10 plus ~5 s awake means the node looks at the air roughly
every 15 s, and `SMOKE_WATCH_MS` makes each of those looks 2 s wide instead of
instantaneous. Together they turn "might catch it" into "almost certainly catches
it". Raise `REPORT_INTERVAL_S` back to 20–30 when you care more about battery
life than about demo responsiveness.

**Each node gets its own numbers.** Calibrate node 2 with its own sensor and
put its values in its own copy of `config.h` (the same file you already edit to
change `NODE_ID`).

---

## 4. Verify on the real system

1. Power the master, power the node, wait for it to appear on the dashboard
   (`http://192.168.4.1`).
2. Leave it alone for a few minutes → smoke stays low, master LED stays green,
   buzzer silent.
3. Hold the lighter to the node → within one report cycle (20 s) the node's own
   buzzer sounds, the master goes red and beeps urgently.
4. Take the lighter away → the reading falls back over 30–60 s and everything
   returns to green.

Step 2 is the one people skip. A detector that cries wolf gets unplugged.

---

## 5. How the numbers are chosen

The sketch picks `SMOKE_SPAN` so that two things are true at once:

- the **lighter peak** lands at index ~1000 — i.e. the lighter you calibrated
  with is full scale, which puts CRITICAL (600) at 60% of its excursion. That
  matters more than it sounds: the reading then spends several seconds above the
  line on the way up *and* on the way down, so a node that only wakes every
  10–15 s still catches a short puff;
- the **clean-air noise band** lands below index ~120 — well under WARNING
  (300), so drift and jitter can never sound the alarm.

Whichever of those two demands the larger span wins. If noise wins, the sketch
says so: the sensor can't be made more sensitive without risking false alarms,
and you should look at the 5 V supply and the AO wiring before pushing further.

Tunable at the top of the sketch:

| `#define`          | Default | Meaning                                         |
|--------------------|---------|-------------------------------------------------|
| `WARMUP_S`         | 90      | heater warm-up before baseline                  |
| `BASELINE_S`       | 30      | clean-air sampling window                       |
| `TRIGGER_S`        | 20      | lighter-test window                             |
| `PEAK_TARGET_IDX`  | 1000    | where a lighter should land (lower = touchier)  |
| `NOISE_TARGET_IDX` | 120     | where clean air may land (lower = safer)        |
| `DRIFT_MARGIN`     | 15      | head-room for slow baseline drift               |

---

## 6. Troubleshooting

| Symptom | Cause / fix |
|---|---|
| **Serial Monitor completely empty** (ESP32-C3) | `Tools → USB CDC On Boot → Enabled`, then re-upload. Off by default, which sends `Serial` to the UART0 pins instead of the USB port. |
| Serial Monitor empty (ESP8266) | Wrong COM port, or the CH340/CP2102 driver isn't installed. Also try unplugging and replugging after upload. |
| **VERDICT: FAIL**, lighter barely moves the reading | Sensor not hot (check 5 V), not warmed up, or the lighter is too far. Hold it 3–5 cm away and press the gas lever without lighting. |
| Baseline above 700 | Still warming up, dirty air, or AO over-driving the ADC. See the 5 V/ADC note in §1. |
| Baseline near 0, never moves | AO not connected, wrong ADC pin, or the module's jumper is on DO (digital) instead of AO. |
| Readings jump around wildly | Weak 5 V supply (a bare 18650 is too low for the heater — use USB or a boost converter), or long unshielded AO wire near the antenna. |
| Alarms with no smoke, hours later | Baseline drifted. Re-run the calibration at the node's real operating temperature, or raise `NOISE_TARGET_IDX`'s effect by increasing `DRIFT_MARGIN`. |
| Node buzzes the instant you power it | Should no longer happen — the node now waits `MQ2_WARMUP_MS` (60 s) on a cold boot before its first reading. Increase it in `config.h` if needed. |
| Cooking/aerosols set it off | Correct behaviour — the MQ-2 also responds to LPG, alcohol and propane. Don't put a node over the stove. |

---

## 7. What the MQ-2 actually is

It is **not** a smoke-particle detector like the optical/ionisation units in a
commercial alarm. It is a heated tin-dioxide (SnO₂) gas sensor: the heater keeps
the SnO₂ film hot, reducing gases (LPG, butane, propane, methane, alcohol,
hydrogen, and the volatiles in smoke) react at its surface and drop its
resistance, which the module reports as a rising voltage on `AO`.

Consequences worth knowing for the report/viva:

- It responds to *combustible gas*, not particulates — so a lighter's raw butane
  gives a much bigger signal than actual smouldering smoke.
- The response is not linear and not calibrated in ppm. Our 0–1000 index is a
  *relative* measure, which is all a threshold alarm needs.
- Rise is fast (seconds), recovery is slow (tens of seconds).
- It is a hobby sensor. This project is a demonstration of a wireless sensor
  network, not a life-safety device.
