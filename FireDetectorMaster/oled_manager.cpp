#include "oled_manager.h"
#include "node_manager.h"
#include "config.h"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h>

static Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

// Shift every y-coordinate down past the panel's damaged top rows.
// Tune the band with OLED_TOP_OFFSET in config.h.
#define Y(v) ((v) + OLED_TOP_OFFSET)

static bool oledReady = false;
static int  currentScreen = 0;
static int  nodeCursor = 0;            // which node detail screen we are on
static unsigned long lastRotate = 0;

// ---------------------------------------------------------------------------
void initOLED()
{
    Wire.begin(I2C_SDA, I2C_SCL);

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR))
    {
        Serial.println(F("SSD1306 not found - check wiring / address"));
        oledReady = false;
        return;
    }

    oledReady = true;
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, Y(0));
    display.println(F("Fire & Smoke"));
    display.println(F("Detection Network"));
    display.println();
    display.println(F("Master starting..."));
    display.display();
}

// --- Screen 0 : system summary --------------------------------------------
static void drawScreen0()
{
    const char* level = "NORMAL";
    switch (worstLevel())
    {
        case LEVEL_CRITICAL: level = "CRITICAL"; break;
        case LEVEL_WARNING:  level = "WARNING";  break;
    }

    display.clearDisplay();

    display.setTextSize(1);
    display.setCursor(0, Y(0));
    display.println(F("FIRE MONITOR"));
    display.drawLine(0, Y(10), OLED_WIDTH - 1, Y(10), SSD1306_WHITE);

    display.setCursor(0, Y(16));
    display.print(F("Nodes : "));
    display.print(onlineCount());
    display.print(F("/"));
    display.println(nodeCount);

    display.setCursor(0, Y(28));
    display.print(F("AP IP : "));
    display.println(WiFi.softAPIP());

    // Big status word (nudged up so the 5px shift doesn't clip it)
    display.setTextSize(2);
    display.setCursor(0, Y(42));
    display.println(level);

    display.display();
}

// --- Screen 1 : per-node detail (cycles through nodes) --------------------
static void drawScreen1()
{
    display.clearDisplay();
    display.setTextSize(1);

    if (nodeCount == 0)
    {
        display.setCursor(0, Y(0));
        display.println(F("No nodes yet."));
        display.println();
        display.println(F("Waiting for sensor"));
        display.println(F("nodes to connect."));
        display.display();
        return;
    }

    if (nodeCursor >= nodeCount) nodeCursor = 0;
    int i = nodeCursor;

    display.setCursor(0, Y(0));
    display.print(F("NODE: "));
    display.println(nodes[i].id);
    display.drawLine(0, Y(10), OLED_WIDTH - 1, Y(10), SSD1306_WHITE);

    display.setCursor(0, Y(15));
    display.print(F("Smoke : "));
    display.println(nodes[i].smoke);

    display.setCursor(0, Y(27));
    display.print(F("Temp  : "));
    display.print(nodes[i].temperature, 1);
    display.println(F(" C"));

    display.setCursor(0, Y(39));
    display.print(F("Humid : "));
    display.print(nodes[i].humidity, 0);
    display.println(F(" %"));

    display.setCursor(0, Y(51));
    display.print(F("State : "));
    display.println(nodeStatus(i));

    display.display();

    nodeCursor++;   // advance for next time this screen shows
}

// --- Screen 2 : alert banner (only meaningful when not normal) ------------
static void drawScreen2()
{
    int level = worstLevel();

    display.clearDisplay();

    if (level == LEVEL_NORMAL)
    {
        display.setTextSize(1);
        display.setCursor(0, Y(0));
        display.println(F("All clear."));
        display.println();
        display.println(F("No active alerts."));
        display.display();
        return;
    }

    display.setTextSize(2);
    display.setCursor(0, Y(6));
    display.println(level == LEVEL_CRITICAL ? F("!! FIRE") : F("WARNING"));

    display.setTextSize(1);
    display.setCursor(0, Y(40));
    // list which nodes are in alert
    for (int i = 0; i < nodeCount; i++)
    {
        if (nodes[i].online && nodeLevel(i) > LEVEL_NORMAL)
        {
            display.print(nodes[i].id);
            display.print(F(" "));
        }
    }
    display.display();
}

static void rotateScreens()
{
    switch (currentScreen)
    {
        case 0: drawScreen0(); break;
        case 1: drawScreen1(); break;
        case 2: drawScreen2(); break;
    }

    // Screen 1 (node detail) is shown once per node before moving on.
    if (currentScreen == 1 && nodeCount > 1 && nodeCursor < nodeCount)
        return;                      // stay on node-detail to show next node

    currentScreen = (currentScreen + 1) % 3;
}

void updateOLED()
{
    if (!oledReady) return;

    unsigned long now = millis();
    if (now - lastRotate < OLED_ROTATE_MS) return;

    lastRotate = now;
    rotateScreens();
}
