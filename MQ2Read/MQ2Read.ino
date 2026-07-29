// =====================================================================
//  MQ-2 READ  -  Fire & Smoke Detection Network
//
//  The simplest possible sketch: read the MQ-2 and print it, once a
//  second. Nothing else - no WiFi, no DHT11, no calibration logic.
//
//  Use it to check the sensor is alive and to watch how it reacts to a
//  lighter. For the numbers that go into config.h, use
//  SmokeCalibration/SmokeCalibration.ino instead.
//
//  Serial Monitor: 115200 baud.
//
//  ESP32-C3 (Super Mini): the Serial Monitor stays EMPTY unless you set
//      Tools -> USB CDC On Boot -> Enabled
//  and re-upload. Without it, Serial goes to the UART0 pins instead of
//  the USB port.
// =====================================================================

// ---- Pin map (same as FireDetectorNode/config.h) --------------------
#if defined(ESP32)
  #define MQ2_PIN    1          // ADC1 - MQ-2 analog out (AO)
  #define ADC_MAX    4095.0     // 12-bit ADC
  #define ADC_VREF   3.3        // full-scale voltage
#elif defined(ESP8266)
  #define MQ2_PIN    A0         // single ADC - MQ-2 analog out (AO)
  #define ADC_MAX    1023.0     // 10-bit ADC
  #define ADC_VREF   3.3
#else
  #define MQ2_PIN    34         // plain ESP32: change to your ADC pin
  #define ADC_MAX    4095.0
  #define ADC_VREF   3.3
#endif

#define READ_EVERY_MS  1000

void setup()
{
    Serial.begin(115200);
    delay(2000);              // USB-CDC boards need a moment to enumerate,
                              // otherwise these first lines are lost
    Serial.println();
    Serial.println(F("MQ-2 read  -  one line per second"));
    Serial.println(F("Let the heater warm up ~60 s before trusting the values."));
    Serial.println();
}

void loop()
{
    int   raw    = analogRead(MQ2_PIN);
    int   scaled = (int)((raw * 1000.0) / ADC_MAX);   // 0..1000, as the node uses
    float volts  = (raw * ADC_VREF) / ADC_MAX;

    // 20-character bar so you can see it move at a glance
    char bar[21];
    int  filled = scaled / 50;
    for (int i = 0; i < 20; i++) bar[i] = (i < filled) ? '#' : '.';
    bar[20] = '\0';

    Serial.printf("raw=%4d   scaled=%4d   %.2f V   [%s]\n",
                  raw, scaled, volts, bar);

    delay(READ_EVERY_MS);
}
