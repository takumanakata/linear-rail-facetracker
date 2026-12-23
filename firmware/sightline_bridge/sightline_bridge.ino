// Sightline bridge — ESP32-S3 (YD-ESP32-S3 / DevKitC-1)
// Puts the GRBL Arduino on the air:
//   * Bluetooth LE (Nordic UART service): the Sightline web app connects from Chrome on a Mac. Full features.
//   * Wi-Fi access point "SIGHTLINE" (password below): a small remote page at http://192.168.4.1 for a phone.
// While nobody is connected, the TX wire is released, so the Arduino's own USB port works as before
// (Sightline over USB, re-flashing GRBL).
//
// Board: "ESP32S3 Dev Module" (Arduino-ESP32 core 3.x). No extra libraries.
// Wiring: GPIO17 (TX) -> Arduino RX (D0) direct   |   GPIO18 (RX) <- Arduino TX (D1) through a 5V->3.3V divider   |   GND - GND
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

static const int PIN_TX = 17, PIN_RX = 18;
static const char *AP_SSID = "SIGHTLINE", *AP_PASS = "sightline";      // change the password if you like (8+ characters)
#define NUS_SVC "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_RXC "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"   // app -> machine
#define NUS_TXC "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"   // machine -> app

HardwareSerial Grbl(1);
WebServer http(80);
BLEServer *bleServer = nullptr;
BLECharacteristic *txChar = nullptr;
volatile bool bleOn = false;
bool engaged = false;
uint32_t lastHttpUse = 0;
String webRx;                       // machine output waiting for the remote page

void engage()  { if (engaged) return; Grbl.begin(115200, SERIAL_8N1, PIN_RX, PIN_TX); engaged = true; }
void release() { if (!engaged) return; Grbl.flush(); Grbl.end(); pinMode(PIN_TX, INPUT); pinMode(PIN_RX, INPUT); engaged = false; }

class SrvCb : public BLEServerCallbacks {
  void onConnect(BLEServer *)    override { bleOn = true; }
  void onDisconnect(BLEServer *) override { bleOn = false; BLEDevice::startAdvertising(); }
};
class RxCb : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c) override {
    String v = c->getValue();
    if (engaged && v.length()) Grbl.write((const uint8_t *)v.c_str(), v.length());
  }
};

// ---- small remote page (served over Wi-Fi) ----
static const char PAGE[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1,user-scalable=no">
<title>Sightline remote</title><style>
body{margin:0;background:#06080b;color:#d9f1fc;font:300 14px "Helvetica Neue",Helvetica,Arial,sans-serif;-webkit-user-select:none;user-select:none;touch-action:none}
h1{font-weight:200;letter-spacing:.4em;font-size:18px;margin:18px 16px 4px}p{margin:0 16px;color:#8fa9b5;font-size:11px;letter-spacing:.08em}
.v{display:flex;gap:10px;margin:14px 16px}.v div{flex:1;border:1px solid #2a3d48;border-radius:16px;padding:10px 12px}.v small{display:block;color:#8fa9b5;font-size:9px;letter-spacing:.3em}.v b{font-weight:100;font-size:30px}
.g{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin:10px 16px}button{background:none;color:#d9f1fc;border:1px solid #3b5563;border-radius:18px;padding:20px 0;font:300 16px inherit;letter-spacing:.2em}
button:active{background:#d9f1fc;color:#06080b}#stop{grid-column:1/4;background:#ff7d33;border-color:#ff7d33;color:#160700;font-weight:500;letter-spacing:.5em}
.r{display:flex;gap:10px;margin:10px 16px;align-items:center}.r label{flex:1;color:#8fa9b5;font-size:11px;letter-spacing:.1em}input{width:80px;background:none;color:#d9f1fc;border:1px solid #3b5563;border-radius:12px;padding:8px;font:inherit;text-align:right}
</style></head><body><h1>SIGHTLINE</h1><p id=s>REMOTE</p>
<div class=v><div><small>RAIL</small><b id=x>—</b></div><div><small>PAN</small><b id=p>—</b></div><div><small>TILT</small><b id=t>—</b></div></div>
<div class=g><button id=stop>STOP</button>
<span></span><button data-j="0,0,1">▲</button><span></span>
<button data-j="0,-1,0">◀</button><button id=z>ZERO</button><button data-j="0,1,0">▶</button>
<span></span><button data-j="0,0,-1">▼</button><span></span>
<button data-j="-1,0,0">RAIL ◀</button><span></span><button data-j="1,0,0">RAIL ▶</button></div>
<div class=r><label>Pan / tilt speed °/s</label><input id=va type=number value=20></div>
<div class=r><label>Rail speed mm/s</label><input id=vr type=number value=40></div>
<div class=r><label><input type=checkbox id=ip style="width:auto"> invert pan</label><label><input type=checkbox id=it style="width:auto"> invert tilt</label></div>
<script>
const $=i=>document.getElementById(i),tx=b=>fetch('/tx',{method:'POST',body:b}).then(r=>{if(r.status==409)$('s').textContent='IN USE BY BLUETOOTH'}).catch(()=>{});
let w=[0,0,0];
document.querySelectorAll('[data-j]').forEach(b=>{const j=b.dataset.j.split(',').map(Number);
 const go=e=>{e.preventDefault();const sp=j[0]?+$('vr').value:+$('va').value,k=j[0]?600:400;
  tx(`$J=G91 G21 ${j[0]?'X'+j[0]*k:''}${j[1]?'Y'+j[1]*k*($('ip').checked?-1:1):''}${j[2]?'Z'+j[2]*k*($('it').checked?-1:1):''} F${sp*60}\n`)},st=e=>{e.preventDefault();tx('\x85')};
 b.addEventListener('pointerdown',go);b.addEventListener('pointerup',st);b.addEventListener('pointercancel',st);b.addEventListener('pointerleave',st)});
$('stop').onclick=()=>tx('\x85');$('z').onclick=()=>tx('G10 L20 P1 X0 Y0 Z0\n');
setInterval(async()=>{await tx('?');try{const r=await(await fetch('/rx')).text(),m=r.match(/<([^|>]+)\|MPos:([-\d.]+),([-\d.]+),([-\d.]+)[^>]*?(?:WCO:([-\d.]+),([-\d.]+),([-\d.]+))?/);
 if(m){if(m[5]!=null)w=[+m[5],+m[6],+m[7]];$('s').textContent=m[1].toUpperCase();$('x').textContent=(m[2]-w[0]).toFixed(0);$('p').textContent=((m[3]-w[1])*($('ip').checked?-1:1)).toFixed(1);$('t').textContent=((m[4]-w[2])*($('it').checked?-1:1)).toFixed(1)}}catch(e){}},250);
</script></body></html>)HTML";

void setup() {
  pinMode(PIN_TX, INPUT); pinMode(PIN_RX, INPUT);
  Serial.begin(115200);                                   // ESP's own USB port: debug only
  // Bluetooth
  BLEDevice::init("SIGHTLINE");
  BLEDevice::setMTU(247);
  bleServer = BLEDevice::createServer();
  bleServer->setCallbacks(new SrvCb());
  BLEService *svc = bleServer->createService(NUS_SVC);
  txChar = svc->createCharacteristic(NUS_TXC, BLECharacteristic::PROPERTY_NOTIFY);
  txChar->addDescriptor(new BLE2902());
  BLECharacteristic *rx = svc->createCharacteristic(NUS_RXC, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  rx->setCallbacks(new RxCb());
  svc->start();
  BLEAdvertising *adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(NUS_SVC); adv->setScanResponse(true);
  BLEDevice::startAdvertising();
  // Wi-Fi access point + remote page
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  http.on("/", []() { http.send_P(200, "text/html", PAGE); });
  http.on("/tx", HTTP_POST, []() {
    if (bleOn) { http.send(409, "text/plain", "busy"); return; }
    lastHttpUse = millis(); engage();
    String b = http.arg("plain");
    Grbl.write((const uint8_t *)b.c_str(), b.length());
    http.send(200, "text/plain", "ok");
  });
  http.on("/rx", []() { lastHttpUse = millis(); http.send(200, "text/plain", webRx); webRx = ""; });
  http.begin();
}

void loop() {
  http.handleClient();
  bool httpOn = (millis() - lastHttpUse) < 3000 && lastHttpUse != 0;
  if (bleOn || httpOn) engage(); else release();
  if (!engaged) { delay(5); return; }
  // machine -> radio
  static uint8_t buf[200]; static size_t n = 0; static uint32_t t0 = 0;
  while (Grbl.available() && n < sizeof(buf)) { if (!n) t0 = millis(); buf[n++] = Grbl.read(); }
  size_t chunk = 20;
  if (bleOn) { uint16_t m = bleServer->getPeerMTU(bleServer->getConnId()); if (m > 23) chunk = min<size_t>(m - 3, sizeof(buf)); }
  if (n && (n >= chunk || buf[n - 1] == '\n' || millis() - t0 > 8)) {
    if (bleOn) { for (size_t i = 0; i < n; i += chunk) { txChar->setValue(buf + i, min(chunk, n - i)); txChar->notify(); delay(2); } }
    else { for (size_t i = 0; i < n; i++) webRx += (char)buf[i]; if (webRx.length() > 2000) webRx.remove(0, webRx.length() - 1000); }
    n = 0;
  }
}
