// Relay web test: ESP32-C3 + SRD-05VDC-SL-C relay module
// Open the IP printed on Serial (115200) and use the ON / OFF buttons.
// Test with nothing connected to COM/NO/NC first.

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

// ---------- CONFIG ----------
const int  PIN_RELAY         = 5;
const bool RELAY_ACTIVE_HIGH = true;   // jumper on H. Set false if jumper is on L.

const char* WIFI_SSID     = "SCHMEE";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

const char* AP_SSID     = "THERMO-ESP32";   // fallback hotspot
const char* AP_PASSWORD = "thermo123";
// ----------------------------

WebServer server(80);
bool relayOn = false;

void relayWrite(bool on) {
    relayOn = on;
    digitalWrite(PIN_RELAY, (on == RELAY_ACTIVE_HIGH) ? HIGH : LOW);
    Serial.printf("Relay %s\n", on ? "ON" : "OFF");
}

const char page[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Relay Test</title>
<style>
body{margin:0;min-height:100vh;display:flex;justify-content:center;align-items:center;
     background:#0b1120;color:#f1f5f9;font-family:Arial,sans-serif}
.box{background:#131e30;border:1px solid #26364d;border-radius:20px;padding:30px;
     width:90%;max-width:340px;text-align:center}
.state{font-size:48px;font-weight:800;margin:20px 0}
.on{color:#38d9b1}.off{color:#fb7185}
button{width:100%;padding:18px;margin-top:12px;border:0;border-radius:12px;
       font-size:18px;font-weight:700;cursor:pointer}
#bOn{background:#38d9b1;color:#0b1120}#bOff{background:#fb7185;color:#0b1120}
small{color:#8193ad}
</style></head><body>
<div class="box">
  <small>RELAY · GPIO <span id="pin">-</span></small>
  <div class="state" id="state">--</div>
  <button id="bOn"  onclick="set(1)">CLOSE (ON)</button>
  <button id="bOff" onclick="set(0)">OPEN (OFF)</button>
  <p><small id="msg"></small></p>
</div>
<script>
function show(d){
  const s=document.getElementById('state');
  s.textContent=d.on?'ON':'OFF';
  s.className='state '+(d.on?'on':'off');
  document.getElementById('pin').textContent=d.pin;
  document.getElementById('msg').textContent='';
}
async function get(){
  try{show(await (await fetch('/state',{cache:'no-store'})).json());}
  catch(e){document.getElementById('msg').textContent='Connection lost';}
}
async function set(v){
  try{show(await (await fetch('/relay?on='+v,{cache:'no-store'})).json());}
  catch(e){document.getElementById('msg').textContent='Command failed';}
}
get(); setInterval(get,2000);
</script></body></html>
)rawliteral";

void sendState() {
    String json = "{\"on\":";
    json += relayOn ? "true" : "false";
    json += ",\"pin\":";
    json += PIN_RELAY;
    json += "}";
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
}

void handleRelay() {
    if (server.hasArg("on")) relayWrite(server.arg("on") == "1");
    sendState();
}

void startWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting to "); Serial.println(WIFI_SSID);

    for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {
        delay(500); Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("Open: http://"); Serial.println(WiFi.localIP());
    } else {
        WiFi.mode(WIFI_AP);
        WiFi.softAP(AP_SSID, AP_PASSWORD);
        Serial.printf("Wi-Fi failed. Join hotspot '%s' (pw %s)\n", AP_SSID, AP_PASSWORD);
        Serial.print("Open: http://"); Serial.println(WiFi.softAPIP());
    }
}

void setup() {
    Serial.begin(115200);

    pinMode(PIN_RELAY, OUTPUT);
    relayWrite(false);                 // OFF as early as possible

    delay(1000);
    Serial.println("\n=== RELAY WEB TEST ===");

    startWiFi();

    server.on("/",      HTTP_GET, []() { server.send_P(200, "text/html", page); });
    server.on("/state", HTTP_GET, sendState);
    server.on("/relay", HTTP_GET, handleRelay);
    server.begin();
}

void loop() {
    server.handleClient();
}