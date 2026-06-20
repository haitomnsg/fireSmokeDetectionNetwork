#include "alert_manager.h"
#include "node_manager.h"
#include "config.h"
#include <Arduino.h>

// Buzzer beep cadence per level (ms ON, ms OFF). 0 = silent.
static const unsigned long WARN_ON  = 200,  WARN_OFF  = 1800;   // slow chirp
static const unsigned long CRIT_ON  = 400,  CRIT_OFF  = 200;    // urgent beep

static unsigned long lastToggle = 0;
static bool buzzerOn = false;

// On a common-anode LED the channels are active-LOW, so we invert the level.
#if RGB_COMMON_ANODE
  #define COLOR_ON  LOW
  #define COLOR_OFF HIGH
#else
  #define COLOR_ON  HIGH
  #define COLOR_OFF LOW
#endif

// Light the requested colour on the single RGB LED.
static void setColor(bool r, bool g, bool b)
{
    digitalWrite(RGB_R, r ? COLOR_ON : COLOR_OFF);
    digitalWrite(RGB_G, g ? COLOR_ON : COLOR_OFF);
    digitalWrite(RGB_B, b ? COLOR_ON : COLOR_OFF);
}

void initAlerts()
{
    pinMode(RGB_R, OUTPUT);
    pinMode(RGB_G, OUTPUT);
    pinMode(RGB_B, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    setColor(false, false, false);        // all channels off
    digitalWrite(BUZZER_PIN, LOW);         // active buzzer silent
}

// Active buzzer: a steady HIGH sounds it, LOW silences it.
static void setBuzzer(bool on)
{
    buzzerOn = on;
    digitalWrite(BUZZER_PIN, on ? HIGH : LOW);
}

void updateAlerts()
{
    int level = worstLevel();

    // --- RGB LED: one colour per level -------------------------------------
    //   NORMAL  -> green
    //   WARNING -> yellow (red + green)
    //   CRITICAL-> red
    setColor(level != LEVEL_NORMAL,                       // R on for warning+critical
             level != LEVEL_CRITICAL,                     // G on for normal+warning
             false);                                      // B unused

    // --- Buzzer: silent when normal, tone otherwise ------------------------
    if (level == LEVEL_NORMAL)
    {
        if (buzzerOn) setBuzzer(false);
        return;
    }

    unsigned long onTime  = (level == LEVEL_CRITICAL) ? CRIT_ON  : WARN_ON;
    unsigned long offTime = (level == LEVEL_CRITICAL) ? CRIT_OFF : WARN_OFF;
    unsigned long now     = millis();

    if (buzzerOn && now - lastToggle >= onTime)
    {
        setBuzzer(false);
        lastToggle = now;
    }
    else if (!buzzerOn && now - lastToggle >= offTime)
    {
        setBuzzer(true);
        lastToggle = now;
    }
}
