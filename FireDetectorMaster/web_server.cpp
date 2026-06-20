#include "web_server.h"
#include "node_manager.h"
#include "config.h"

#include <ESP8266WebServer.h>

static ESP8266WebServer server(80);

// ---------------------------------------------------------------------------
//  Dashboard page (served from flash to save RAM).
//  Plain HTML + JS, no external dependencies, auto-refreshes every 3 s.
// ---------------------------------------------------------------------------
static const char DASHBOARD_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Fire & Smoke Monitor</title>
<style>
  :root{--bg:#0f1116;--card:#1b1f2a;--ok:#2ecc71;--warn:#f1c40f;--crit:#e74c3c;--off:#7f8c8d;--txt:#e8e8e8;}
  *{box-sizing:border-box;font-family:system-ui,Segoe UI,Roboto,sans-serif;}
  body{margin:0;background:var(--bg);color:var(--txt);}
  header{padding:18px 22px;border-bottom:1px solid #2a2f3a;display:flex;align-items:center;gap:14px;flex-wrap:wrap;}
  header h1{font-size:20px;margin:0;}
  #banner{margin-left:auto;padding:8px 16px;border-radius:8px;font-weight:700;letter-spacing:.5px;background:var(--ok);color:#05210f;}
  #banner.warn{background:var(--warn);color:#3a2e00;}
  #banner.crit{background:var(--crit);color:#2b0000;animation:flash 1s infinite;}
  @keyframes flash{50%{opacity:.55;}}
  #meta{padding:10px 22px;color:#9aa3b2;font-size:13px;}
  main{display:grid;gap:16px;padding:22px;grid-template-columns:repeat(auto-fill,minmax(260px,1fr));}
  .card{background:var(--card);border-radius:12px;padding:16px 18px;border-left:6px solid var(--off);}
  .card.NORMAL{border-color:var(--ok);} .card.WARNING{border-color:var(--warn);}
  .card.CRITICAL{border-color:var(--crit);} .card.OFFLINE{border-color:var(--off);opacity:.6;}
  .card h2{margin:0 0 8px;font-size:17px;display:flex;justify-content:space-between;}
  .pill{font-size:11px;padding:3px 9px;border-radius:20px;background:#000;}
  .NORMAL .pill{background:var(--ok);color:#05210f;} .WARNING .pill{background:var(--warn);color:#3a2e00;}
  .CRITICAL .pill{background:var(--crit);color:#2b0000;} .OFFLINE .pill{background:var(--off);}
  .row{display:flex;justify-content:space-between;padding:5px 0;border-bottom:1px solid #2a2f3a;font-size:14px;}
  .row span:first-child{color:#9aa3b2;}
  .empty{grid-column:1/-1;text-align:center;color:#9aa3b2;padding:60px 0;}
  footer{padding:14px 22px;color:#6b7280;font-size:12px;border-top:1px solid #2a2f3a;}
</style>
</head>
<body>
<header>
  <h1>🔥 Fire &amp; Smoke Detection Network</h1>
  <div id="banner">NORMAL</div>
</header>
<div id="meta">connecting...</div>
<main id="grid"><div class="empty">Loading...</div></main>
<footer>Auto-refresh every 3 s &middot; API: <code>/api/nodes</code>, <code>/api/status</code></footer>

<script>
async function refresh(){
  try{
    const [s,n] = await Promise.all([
      fetch('/api/status').then(r=>r.json()),
      fetch('/api/nodes').then(r=>r.json())
    ]);

    const banner = document.getElementById('banner');
    banner.textContent = s.level;
    banner.className = s.level==='CRITICAL' ? 'crit' : s.level==='WARNING' ? 'warn' : '';

    document.getElementById('meta').textContent =
      `Nodes online: ${s.online}/${s.nodes}  ·  Master uptime: ${s.uptime}s`;

    const grid = document.getElementById('grid');
    if(!n.nodes.length){
      grid.innerHTML = '<div class="empty">No sensor nodes have reported yet.</div>';
      return;
    }
    grid.innerHTML = n.nodes.map(nd=>`
      <div class="card ${nd.status}">
        <h2>${nd.id} <span class="pill">${nd.status}</span></h2>
        <div class="row"><span>Smoke</span><span>${nd.smoke} / 1000</span></div>
        <div class="row"><span>Temperature</span><span>${nd.temperature} &deg;C</span></div>
        <div class="row"><span>Humidity</span><span>${nd.humidity} %</span></div>
        <div class="row"><span>Last seen</span><span>${nd.age}s ago</span></div>
      </div>`).join('');
  }catch(e){
    document.getElementById('meta').textContent = 'connection lost...';
  }
}
refresh();
setInterval(refresh, 3000);
</script>
</body>
</html>
)HTML";

// ---------------------------------------------------------------------------
//  Route handlers
// ---------------------------------------------------------------------------
static void handleRoot()
{
    server.send_P(200, "text/html", DASHBOARD_HTML);
}

static void handleStatus()
{
    server.send(200, "application/json", statusToJson());
}

static void handleNodes()
{
    server.send(200, "application/json", nodesToJson());
}

// /api/register?id=NODE_01
static void handleRegister()
{
    if (!server.hasArg("id"))
    {
        server.send(400, "application/json", "{\"error\":\"missing id\"}");
        return;
    }

    int i = registerNode(server.arg("id"));
    if (i == -1)
    {
        server.send(507, "application/json", "{\"error\":\"node table full\"}");
        return;
    }

    Serial.print(F("Registered node: "));
    Serial.println(server.arg("id"));
    server.send(200, "application/json", "{\"ok\":true}");
}

// /api/data?id=NODE_01&smoke=320&temp=42.5&hum=55
static void handleData()
{
    if (!server.hasArg("id"))
    {
        server.send(400, "application/json", "{\"error\":\"missing id\"}");
        return;
    }

    String id    = server.arg("id");
    int    smoke = server.hasArg("smoke") ? server.arg("smoke").toInt()   : 0;
    float  temp  = server.hasArg("temp")  ? server.arg("temp").toFloat()  : 0.0;
    float  hum   = server.hasArg("hum")   ? server.arg("hum").toFloat()   : 0.0;

    int i = updateNodeData(id, smoke, temp, hum);
    if (i == -1)
    {
        server.send(507, "application/json", "{\"error\":\"node table full\"}");
        return;
    }

    Serial.printf("DATA  %s  smoke=%d  temp=%.1f  hum=%.0f  -> %s\n",
                  id.c_str(), smoke, temp, hum, nodeStatus(i).c_str());

    // Echo back the master's verdict so the node can sound its own buzzer.
    String resp = "{\"status\":\"" + nodeStatus(i) + "\"}";
    server.send(200, "application/json", resp);
}

static void handleNotFound()
{
    server.send(404, "text/plain", "404: Not found");
}

// ---------------------------------------------------------------------------
//  Setup / loop
// ---------------------------------------------------------------------------
void initWebServer()
{
    server.on("/",             handleRoot);
    server.on("/api/status",   handleStatus);
    server.on("/api/nodes",    handleNodes);
    server.on("/api/register", handleRegister);
    server.on("/api/data",     handleData);
    server.onNotFound(handleNotFound);

    server.begin();
    Serial.println(F("HTTP server started on port 80"));
}

void handleWebServer()
{
    server.handleClient();
}
