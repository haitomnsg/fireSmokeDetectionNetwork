#ifndef NODE_MANAGER_H
#define NODE_MANAGER_H

#include <Arduino.h>

#define MAX_NODES 10

struct NodeData
{
    String id;
    int smoke;              // 0..1000 scaled smoke level
    float temperature;      // deg C
    float humidity;         // %RH (from DHT11)
    bool online;
    unsigned long lastSeen; // millis() of last received packet
};

extern NodeData nodes[MAX_NODES];
extern int nodeCount;

// Registration / data update -------------------------------------------------
// Returns the index of the node, creating a new slot if needed (-1 if full).
int registerNode(String id);

// Stores a fresh reading for a node, registering it if unknown.
// Returns the node index, or -1 if the table is full.
int updateNodeData(String id, int smoke, float temperature, float humidity);

// Status helpers -------------------------------------------------------------
void updateNodeStatus();          // marks nodes offline after NODE_TIMEOUT_MS
int  findNode(String id);         // index of node, or -1
String nodeStatus(int index);     // "NORMAL" / "WARNING" / "CRITICAL" / "OFFLINE"
int  nodeLevel(int index);        // LEVEL_NORMAL / WARNING / CRITICAL (offline -> NORMAL)
int  worstLevel();                // worst level across all ONLINE nodes
int  onlineCount();               // number of nodes currently online

// JSON serialisation for the web API -----------------------------------------
String nodesToJson();             // {"nodes":[ ... ]}
String statusToJson();            // {"nodes":N,"online":N,"level":"...","uptime":ms}

#endif
