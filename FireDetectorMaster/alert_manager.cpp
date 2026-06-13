#include "alert_manager.h"
#include "node_manager.h"
#include "config.h"
#include <Arduino.h>

// Buzzer beep cadence per level (ms ON, ms OFF). 0 = silent.
static const unsigned long WARN_ON  = 200,  WARN_OFF  = 1800;   // slow chirp
static const unsigned long CRIT_ON  = 400,  CRIT_OFF  = 200;    // urgent beep

static unsigned long lastToggle = 0;
static bool buzzerOn = false;

void initAlerts()
{
    pinMode(LED_GREEN,  OUTPUT);
    pinMode(LED_YELLOW, OUTPUT);
    pinMode(LED_RED,    OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    digitalWrite(LED_GREEN,  LOW);
    digitalWrite(LED_YELLOW, LOW);
    digitalWrite(LED_RED,    LOW);
    digitalWrite(BUZZER_PIN, LOW);
}

static void setBuzzer(bool on)
{
    buzzerOn = on;
    digitalWrite(BUZZER_PIN, on ? HIGH : LOW);
}

void updateAlerts()
{
    int level = worstLevel();

    // --- LEDs: one solid LED per level -------------------------------------
    digitalWrite(LED_GREEN,  level == LEVEL_NORMAL);
    digitalWrite(LED_YELLOW, level == LEVEL_WARNING);
    digitalWrite(LED_RED,    level == LEVEL_CRITICAL);

    // --- Buzzer: silent when normal, chirping otherwise --------------------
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
