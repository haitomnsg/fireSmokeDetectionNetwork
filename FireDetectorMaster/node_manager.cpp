#include "node_manager.h"
#include "config.h"

NodeData nodes[MAX_NODES];
int nodeCount = 0;

// ---------------------------------------------------------------------------
//  Registration / data update
// ---------------------------------------------------------------------------
int registerNode(String id)
{
    int i = findNode(id);
    if (i != -1) return i;            // already known

    if (nodeCount >= MAX_NODES) return -1;   // table full

    i = nodeCount++;
    nodes[i].id          = id;
    nodes[i].smoke       = 0;
    nodes[i].temperature = 0.0;
    nodes[i].humidity    = 0.0;
    nodes[i].online      = true;
    nodes[i].lastSeen    = millis();
    return i;
}

int updateNodeData(String id, int smoke, float temperature, float humidity)
{
    int i = registerNode(id);
    if (i == -1) return -1;

    nodes[i].smoke       = smoke;
    nodes[i].temperature = temperature;
    nodes[i].humidity    = humidity;
    nodes[i].online      = true;
    nodes[i].lastSeen    = millis();
    return i;
}

// ---------------------------------------------------------------------------
//  Status helpers
// ---------------------------------------------------------------------------
void updateNodeStatus()
{
    unsigned long now = millis();

    for (int i = 0; i < nodeCount; i++)
    {
        if (now - nodes[i].lastSeen > NODE_TIMEOUT_MS)
        {
            nodes[i].online = false;
        }
    }
}

int findNode(String id)
{
    for (int i = 0; i < nodeCount; i++)
    {
        if (nodes[i].id == id) return i;
    }
    return -1;
}

int nodeLevel(int index)
{
    if (index < 0 || index >= nodeCount) return LEVEL_NORMAL;
    if (!nodes[index].online)            return LEVEL_NORMAL;

    if (nodes[index].smoke >= SMOKE_CRIT || nodes[index].temperature >= TEMP_CRIT)
        return LEVEL_CRITICAL;

    if (nodes[index].smoke >= SMOKE_WARN || nodes[index].temperature >= TEMP_WARN)
        return LEVEL_WARNING;

    return LEVEL_NORMAL;
}

String nodeStatus(int index)
{
    if (index < 0 || index >= nodeCount) return "UNKNOWN";
    if (!nodes[index].online)            return "OFFLINE";

    switch (nodeLevel(index))
    {
        case LEVEL_CRITICAL: return "CRITICAL";
        case LEVEL_WARNING:  return "WARNING";
        default:             return "NORMAL";
    }
}

int worstLevel()
{
    int worst = LEVEL_NORMAL;
    for (int i = 0; i < nodeCount; i++)
    {
        if (!nodes[i].online) continue;
        int l = nodeLevel(i);
        if (l > worst) worst = l;
    }
    return worst;
}

int onlineCount()
{
    int n = 0;
    for (int i = 0; i < nodeCount; i++)
        if (nodes[i].online) n++;
    return n;
}

// ---------------------------------------------------------------------------
//  JSON serialisation
// ---------------------------------------------------------------------------
String nodesToJson()
{
    String json = "{\"nodes\":[";

    for (int i = 0; i < nodeCount; i++)
    {
        if (i > 0) json += ",";
        json += "{";
        json += "\"id\":\""          + nodes[i].id + "\",";
        json += "\"smoke\":"         + String(nodes[i].smoke) + ",";
        json += "\"temperature\":"   + String(nodes[i].temperature, 1) + ",";
        json += "\"humidity\":"      + String(nodes[i].humidity, 0) + ",";
        json += "\"status\":\""      + nodeStatus(i) + "\",";
        json += "\"online\":"        + String(nodes[i].online ? "true" : "false") + ",";
        json += "\"age\":"           + String((millis() - nodes[i].lastSeen) / 1000);
        json += "}";
    }

    json += "]}";
    return json;
}

String statusToJson()
{
    const char* level = "NORMAL";
    switch (worstLevel())
    {
        case LEVEL_CRITICAL: level = "CRITICAL"; break;
        case LEVEL_WARNING:  level = "WARNING";  break;
    }

    String json = "{";
    json += "\"nodes\":"  + String(nodeCount) + ",";
    json += "\"online\":" + String(onlineCount()) + ",";
    json += "\"level\":\"" + String(level) + "\",";
    json += "\"uptime\":" + String(millis() / 1000);
    json += "}";
    return json;
}
