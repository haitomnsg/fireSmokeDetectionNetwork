// =====================================================================
//  Wireless Modular Fire & Smoke Detection Network
//  MASTER / Monitoring Station   -   ESP8266 (NodeMCU / Wemos D1 mini)
//
//  Responsibilities:
//    - Create a WiFi Access Point that sensor nodes connect to
//    - Receive node readings over a small HTTP/REST API
//    - Show live status on an SSD1306 OLED (rotating screens)
//    - Drive status LEDs + buzzer based on the worst node condition
//    - Serve a live web dashboard at http://192.168.4.1
//
//  All pins / thresholds / credentials live in config.h
// =====================================================================

#include "config.h"
#include "wifi_manager.h"
#include "node_manager.h"
#include "oled_manager.h"
#include "web_server.h"
#include "alert_manager.h"

void setup()
{
    Serial.begin(115200);
    delay(100);
    Serial.println();
    Serial.println(F("=== Fire & Smoke Master starting ==="));

    initOLED();        // bring the display up first so we can show progress
    initAlerts();      // LEDs + buzzer
    initWiFi();        // start the Access Point
    initWebServer();   // start the HTTP API + dashboard

    Serial.println(F("Master ready."));
}

void loop()
{
    handleWebServer();   // service incoming HTTP requests from nodes / browsers
    updateNodeStatus();  // expire nodes that stopped reporting
    updateAlerts();      // LEDs + buzzer follow the worst node level
    updateOLED();        // rotate the on-device display
}
