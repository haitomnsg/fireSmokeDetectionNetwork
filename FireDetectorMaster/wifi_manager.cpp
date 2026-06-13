#include "wifi_manager.h"
#include "config.h"
#include <ESP8266WiFi.h>

void initWiFi()
{
    WiFi.mode(WIFI_AP);

    bool ok = WiFi.softAP(AP_SSID, AP_PASS);

    Serial.println();
    Serial.println(ok ? F("Access Point started") : F("Access Point FAILED"));

    Serial.print(F("SSID  : "));
    Serial.println(AP_SSID);

    Serial.print(F("AP IP : "));
    Serial.println(WiFi.softAPIP());     // default 192.168.4.1
}
