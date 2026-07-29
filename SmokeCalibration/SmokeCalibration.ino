// =====================================================================
//  MQ-2 CALIBRATION SKETCH   -   Fire & Smoke Detection Network
//
//  Purpose: find the two numbers the node firmware needs so that a real
//  smoke/gas source (a lighter) raises an alarm while clean room air
//  never does:
//
//      SMOKE_BASELINE  - what the sensor reads in clean air
//      SMOKE_SPAN      - how far above baseline counts as "full scale"
//
//  The node maps its raw ADC reading through those two numbers into a
//  0..1000 "smoke index", so the master's thresholds (WARN 300,
//  CRIT 600) mean the same thing on every node no matter how each
//  individual MQ-2 happens to sit.
//
//  Flow:  warm up -> capture clean-air baseline -> live readings
//         -> press 't' and hold a lighter to the sensor
//         -> press 'p' for the config lines to paste into config.h
//
//  Serial Monitor: 115200 baud, line ending "Newline" (or any).
//  No WiFi, no deep sleep - this sketch only reads the MQ-2.
//
//  ESP32-C3 (Super Mini): the Serial Monitor stays EMPTY unless you set
//      Tools -> USB CDC On Boot -> Enabled
//  and re-upload. Without it, Serial goes to the UART0 pins instead of
//  the USB port.
// =====================================================================

// ---------------------------------------------------------------------
//  Pin map  -  MUST match FireDetectorNode/config.h
// ---------------------------------------------------------------------
#if defined(ESP32)
  #define MQ2_PIN          1          // ADC1 - MQ-2 analog out (AO)
  #define ADC_MAX          4095.0     // 12-bit ADC
#elif defined(ESP8266)
  #define MQ2_PIN          A0         // single ADC - MQ-2 analog out (AO)
  #define ADC_MAX          1023.0     // 10-bit ADC
#else
  #define MQ2_PIN          34         // plain ESP32: change to your ADC pin
  #define ADC_MAX          4095.0
#endif

// ---------------------------------------------------------------------
//  Calibration settings
// ---------------------------------------------------------------------
#define SMOKE_SCALE_MAX    1000       // node/master work on a 0..1000 index
#define IDX_WARN           300        // master's SMOKE_WARN
#define IDX_CRIT           600        // master's SMOKE_CRIT

#define WARMUP_S           90         // MQ-2 heater warm-up before baseline
#define BASELINE_S         30         // clean-air sampling window
#define TRIGGER_S          20         // lighter-test window
#define SAMPLE_AVG_N       16         // ADC reads averaged per sample
#define LIVE_EVERY_MS      500        // live line refresh

// Where we want a lighter to land on the 0..1000 index. At 1000 the
// lighter you calibrate with IS full scale, which puts CRITICAL (600) at
// 60% of its excursion - low enough that the reading spends several
// seconds above the line on the way up AND on the way down, so a node
// that only wakes now and then still catches it.
#define PEAK_TARGET_IDX    1000

// Where clean-air wobble is allowed to land. Well under WARN (300) so a
// quiet room can never chirp the buzzer.
#define NOISE_TARGET_IDX   120

// Extra head-room (in scaled units) added to the measured noise band to
// absorb slow drift: the MQ-2 baseline moves with temperature, humidity
// and supply voltage over minutes/hours.
#define DRIFT_MARGIN       15

// ---------------------------------------------------------------------
//  State
// ---------------------------------------------------------------------
static float baselineMean = 0;      // clean-air average (scaled 0..1000)
static float baselineSd   = 0;      // std-dev of the clean-air window
static float noiseBand    = 0;      // how far above the mean clean air wanders
static float peakScaled   = 0;      // highest reading seen during a trigger test
static bool  haveBaseline = false;
static bool  havePeak     = false;

static int   cfgBaseline  = 0;      // the numbers to paste into config.h
static int   cfgSpan      = 0;

static unsigned long lastLive = 0;

// ---------------------------------------------------------------------
//  Sampling helpers
// ---------------------------------------------------------------------
static int readRaw()
{
    uint32_t sum = 0;
    for (uint8_t i = 0; i < SAMPLE_AVG_N; i++)
    {
        sum += analogRead(MQ2_PIN);
        delay(2);
    }
    return (int)(sum / SAMPLE_AVG_N);
}

static float toScaled(int raw)
{
    float s = ((float)raw * SMOKE_SCALE_MAX) / ADC_MAX;
    return (s > SMOKE_SCALE_MAX) ? SMOKE_SCALE_MAX : s;
}

// Same maths the node firmware runs: baseline-relative 0..1000 index.
static int toIndex(float scaled)
{
    if (cfgSpan < 1) return 0;
    long idx = (long)(((scaled - cfgBaseline) * SMOKE_SCALE_MAX) / cfgSpan);
    if (idx < 0) idx = 0;
    if (idx > SMOKE_SCALE_MAX) idx = SMOKE_SCALE_MAX;
    return (int)idx;
}

// Plain RAM strings: Serial.printf("%s") cannot read PROGMEM/F() text on
// the ESP8266.
static const char *levelName(int idx)
{
    if (idx >= IDX_CRIT) return "CRITICAL";
    if (idx >= IDX_WARN) return "WARNING";
    return "NORMAL";
}

// ---------------------------------------------------------------------
//  Turn the measurements into SMOKE_BASELINE / SMOKE_SPAN
//
//  Two constraints pull on the span:
//    - big enough that clean-air noise stays below NOISE_TARGET_IDX
//    - small enough that the lighter peak reaches PEAK_TARGET_IDX
//  The larger (less twitchy) of the two wins; if noise wins, the sensor
//  simply cannot be made more sensitive without false alarms.
// ---------------------------------------------------------------------
static void recomputeConfig()
{
    cfgBaseline = (int)(baselineMean + 0.5f);

    float spanFromNoise = (noiseBand * SMOKE_SCALE_MAX) / NOISE_TARGET_IDX;
    float spanFromPeak  = 0;

    if (havePeak && peakScaled > baselineMean)
    {
        spanFromPeak = ((peakScaled - baselineMean) * SMOKE_SCALE_MAX) / PEAK_TARGET_IDX;
    }

    float span = (spanFromPeak > spanFromNoise) ? spanFromPeak : spanFromNoise;
    if (span < 20) span = 20;                 // never allow a hair trigger

    cfgSpan = (int)(span + 0.5f);
}

// ---------------------------------------------------------------------
//  Phase 1 - heater warm-up
// ---------------------------------------------------------------------
static void warmUp()
{
    Serial.print(F("Warming up the MQ-2 heater for "));
    Serial.print(WARMUP_S);
    Serial.println(F(" s. Keep the air clean."));
    Serial.println(F("(Press any key to skip - readings will be less stable.)"));

    for (int s = WARMUP_S; s > 0; s--)
    {
        if (Serial.available())
        {
            while (Serial.available()) Serial.read();
            Serial.println(F("\nWarm-up skipped."));
            return;
        }
        if (s % 10 == 0)
        {
            Serial.print(s);
            Serial.print(F("s "));
        }
        else
        {
            Serial.print('.');
        }
        delay(1000);
    }
    Serial.println(F("\nWarm-up done."));
}

// ---------------------------------------------------------------------
//  Phase 2 - clean-air baseline
// ---------------------------------------------------------------------
static void captureBaseline()
{
    Serial.println();
    Serial.println(F("--- BASELINE ---------------------------------------"));
    Serial.print(F("Sampling clean air for "));
    Serial.print(BASELINE_S);
    Serial.println(F(" s. No lighter, no cooking, no breathing on it."));

    const int    samples = BASELINE_S * 5;         // 5 samples/second
    double       sum = 0, sumSq = 0;
    float        lo = SMOKE_SCALE_MAX, hi = 0;

    for (int i = 0; i < samples; i++)
    {
        float s = toScaled(readRaw());
        sum   += s;
        sumSq += (double)s * s;
        if (s < lo) lo = s;
        if (s > hi) hi = s;

        if (i % 25 == 0) Serial.print('.');
        delay(160);                                 // ~200 ms incl. sampling
    }
    Serial.println();

    baselineMean = (float)(sum / samples);
    float var    = (float)(sumSq / samples) - (baselineMean * baselineMean);
    baselineSd   = (var > 0) ? sqrt(var) : 0;

    // Clean air can realistically reach this far above the mean.
    float spread = hi - baselineMean;
    float three  = 3.0f * baselineSd;
    noiseBand    = ((spread > three) ? spread : three) + DRIFT_MARGIN;

    haveBaseline = true;
    recomputeConfig();

    Serial.printf("clean air: mean=%.1f  min=%.1f  max=%.1f  sd=%.2f\n",
                  baselineMean, lo, hi, baselineSd);
    Serial.printf("noise band (incl. %d drift margin) = %.1f\n",
                  DRIFT_MARGIN, noiseBand);

    if (baselineMean > 700)
    {
        Serial.println(F("!! baseline is very high (>700). The sensor is either"));
        Serial.println(F("!! still warming up, in dirty air, or its AO pin is"));
        Serial.println(F("!! over-driving the ADC. Fix that before continuing."));
    }
    Serial.println(F("Now press 't' and hold a lighter near the sensor."));
    Serial.println(F("----------------------------------------------------"));
}

// ---------------------------------------------------------------------
//  Phase 3 - lighter test
// ---------------------------------------------------------------------
static void captureTrigger()
{
    if (!haveBaseline)
    {
        Serial.println(F("Take a baseline first (press 'b')."));
        return;
    }

    Serial.println();
    Serial.println(F("--- LIGHTER TEST -----------------------------------"));
    Serial.printf("%d s window. Hold the lighter 5-10 cm from the MQ-2 and\n",
                  TRIGGER_S);
    Serial.println(F("press the gas lever (unlit butane is the strongest"));
    Serial.println(F("signal), or light it and let the flame gases drift in."));
    Serial.println(F("Do NOT put the flame on the sensor - you'll cook it."));
    Serial.println();

    float localPeak   = 0;
    unsigned long end = millis() + (unsigned long)TRIGGER_S * 1000UL;

    while ((long)(millis() - end) < 0)
    {
        float s = toScaled(readRaw());
        if (s > localPeak) localPeak = s;

        Serial.printf("  scaled=%6.1f   delta=%+6.1f   peak=%6.1f\n",
                      s, s - baselineMean, localPeak);
        delay(300);
    }

    // The latest run wins, so "press t, test, press p" always reflects what
    // just happened. A weak run can only make the config MORE sensitive, and
    // the noise floor in recomputeConfig() stops that becoming a false alarm.
    peakScaled = localPeak;
    havePeak   = true;
    recomputeConfig();

    Serial.printf("\npeak this run = %.1f  (%+.1f above baseline)\n",
                  localPeak, localPeak - baselineMean);
    Serial.println(F("Let the sensor recover ~30 s, then press 'p' for the report."));
    Serial.println(F("----------------------------------------------------"));
}

// ---------------------------------------------------------------------
//  Report
// ---------------------------------------------------------------------
static void printReport()
{
    Serial.println();
    Serial.println(F("======================================================"));
    Serial.println(F("  CALIBRATION REPORT"));
    Serial.println(F("======================================================"));

    if (!haveBaseline)
    {
        Serial.println(F("No baseline yet - press 'b'."));
        return;
    }

    recomputeConfig();

    int noiseIdx = toIndex(baselineMean + noiseBand);
    int peakIdx  = havePeak ? toIndex(peakScaled) : -1;

    Serial.printf("clean air mean ....... %.1f  (scaled 0..1000)\n", baselineMean);
    Serial.printf("clean air noise band .. %.1f  -> index %d\n", noiseBand, noiseIdx);
    if (havePeak)
        Serial.printf("lighter peak ......... %.1f  -> index %d (%s)\n",
                      peakScaled, peakIdx, levelName(peakIdx));
    else
        Serial.println(F("lighter peak ......... not measured yet (press 't')"));

    Serial.println();
    Serial.println(F("Paste these two lines into FireDetectorNode/config.h:"));
    Serial.println();
    Serial.printf("    #define SMOKE_BASELINE     %d\n", cfgBaseline);
    Serial.printf("    #define SMOKE_SPAN         %d\n", cfgSpan);
    Serial.println();
    Serial.printf("With those, the node reports WARNING above a raw scaled\n"
                  "value of %.0f and CRITICAL above %.0f.\n",
                  cfgBaseline + (cfgSpan * (float)IDX_WARN / SMOKE_SCALE_MAX),
                  cfgBaseline + (cfgSpan * (float)IDX_CRIT / SMOKE_SCALE_MAX));
    Serial.println();

    // --- verdict ----------------------------------------------------------
    if (!havePeak)
    {
        Serial.println(F("VERDICT: incomplete - run the lighter test ('t')."));
    }
    else if (peakIdx < IDX_WARN)
    {
        Serial.println(F("VERDICT: FAIL - the lighter barely moves this sensor."));
        Serial.println(F("  * hold the lighter closer (3-5 cm) and press the gas"));
        Serial.println(F("    lever without lighting it, then retry 't'"));
        Serial.println(F("  * check the MQ-2 heater really has 5 V (it should be"));
        Serial.println(F("    warm to the touch)"));
        Serial.println(F("  * give it a longer warm-up; a brand-new MQ-2 wants"));
        Serial.println(F("    24 h powered before it behaves"));
    }
    else if (peakIdx < IDX_CRIT)
    {
        Serial.println(F("VERDICT: OK - a lighter reaches WARNING but not CRITICAL."));
        Serial.println(F("  Usable. For the node's own buzzer to fire, either get"));
        Serial.println(F("  a stronger sample (closer / more gas) and re-run 't',"));
        Serial.println(F("  or lower SMOKE_CRIT_LOCAL in the node's config.h."));
    }
    else
    {
        Serial.println(F("VERDICT: PASS - lighter = CRITICAL, clean air = NORMAL."));
    }

    if (noiseIdx > NOISE_TARGET_IDX)
    {
        Serial.println();
        Serial.println(F("NOTE: clean air is noisy; sensitivity was capped to keep"));
        Serial.println(F("      false alarms away. Check the 5 V supply and that"));
        Serial.println(F("      the AO wire isn't running next to the antenna."));
    }
    Serial.println(F("======================================================"));
}

// ---------------------------------------------------------------------
//  Serial commands
// ---------------------------------------------------------------------
static void printHelp()
{
    Serial.println();
    Serial.println(F("commands:  b = re-take clean-air baseline"));
    Serial.println(F("           t = lighter test (records the peak)"));
    Serial.println(F("           p = print report + config lines"));
    Serial.println(F("           z = forget the recorded peak"));
    Serial.println(F("           h = this help"));
}

static void handleSerial()
{
    if (!Serial.available()) return;

    char c = Serial.read();
    while (Serial.available()) Serial.read();       // drop line endings

    switch (c)
    {
        case 'b': case 'B': captureBaseline(); break;
        case 't': case 'T': captureTrigger();  break;
        case 'p': case 'P': printReport();     break;
        case 'z': case 'Z':
            peakScaled = 0;
            havePeak   = false;
            recomputeConfig();
            Serial.println(F("peak cleared."));
            break;
        case 'h': case 'H': case '?': printHelp(); break;
        default: break;                              // ignore \r \n and typos
    }
}

// ---------------------------------------------------------------------
//  Live line
// ---------------------------------------------------------------------
static void printLive()
{
    int   raw    = readRaw();
    float scaled = toScaled(raw);
    int   idx    = toIndex(scaled);

    char bar[11];
    int  filled = idx / 100;
    for (int i = 0; i < 10; i++) bar[i] = (i < filled) ? '#' : '.';
    bar[10] = '\0';

    Serial.printf("raw=%4d  scaled=%6.1f  index=%4d [%s] %-8s  peak=%.0f\n",
                  raw, scaled, idx, bar, levelName(idx),
                  havePeak ? peakScaled : 0.0f);
}

// ---------------------------------------------------------------------
void setup()
{
    Serial.begin(115200);
    delay(2000);              // USB-CDC boards need a moment to enumerate,
                              // otherwise these first lines are lost
    Serial.println();
    Serial.println(F("======================================================"));
    Serial.println(F("  MQ-2 CALIBRATION  -  Fire & Smoke Detection Network"));
    Serial.println(F("======================================================"));

#if defined(ESP32)
    analogReadResolution(12);
#endif

    warmUp();
    captureBaseline();
    printHelp();
    Serial.println();
}

void loop()
{
    handleSerial();

    if (millis() - lastLive >= LIVE_EVERY_MS)
    {
        lastLive = millis();
        printLive();
    }
}
