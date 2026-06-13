#ifndef ALERT_MANAGER_H
#define ALERT_MANAGER_H

// Sets up the LED and buzzer pins.
void initAlerts();

// Reads the worst node level and drives the LEDs + buzzer accordingly.
// Non-blocking: call it every loop().
void updateAlerts();

#endif
