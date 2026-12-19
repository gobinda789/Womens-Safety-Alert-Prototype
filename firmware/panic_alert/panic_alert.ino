// Women Safety Panic Device - FINAL prototype code (ESP32)
//
// Phone 1: http://192.168.4.1/contact1  -> "Your daughter needs help!"
// Phone 2: http://192.168.4.1/contact2  -> "Your sister needs help!"
// Phone 3: http://192.168.4.1/police    -> Stage 2 dispatch screen
//
// Wiring: Button GPIO4-GND | Motor transistor GPIO18 (via 1k) | Buzzer1 GPIO19 | Buzzer2 GPIO21
//
// HOW THE BUTTON WORKS
//   Hold 2 seconds (no alert)            -> send PANIC ALERT (Stage 1)
//   Short press within first 10 seconds  -> CANCEL (false alarm)
//   Short press after 10 seconds         -> go to Stage 2 (police) immediately
//
// AUTOMATIC ESCALATION TO STAGE 2
//   - nobody says "I am coming" within 60 seconds, OR
//   - both contacts press "Cannot help"
//
// Location is SIMULATED (random from 5 places) for the prototype.

#include <WiFi.h>
#include <WebServer.h>

// ---------- Wi-Fi settings ----------
const bool USE_AP = true;              // true = ESP32 makes its own Wi-Fi (recommended)
const char* AP_SSID  = "PanicDevice";
const char* AP_PASS  = "12345678";     // at least 8 characters
const char* STA_SSID = "YOUR_WIFI";    // only used if USE_AP = false
const char* STA_PASS = "YOUR_PASSWORD";

// ---------- Pins ----------
const int BTN = 4, VIB = 18, BUZ1 = 19, BUZ2 = 21;

// ---------- Timing ----------
const unsigned long LONG_PRESS = 2000;    // hold time to send alert (ms)
const unsigned long CANCEL_MS  = 10000;   // cancel window after alert (ms)
const unsigned long WAIT_MS    = 60000;   // auto-escalate time (ms)

// ---------- Simulated locations (prototype) ----------
const int NUM_PLACES = 10;
const char* PLACES[NUM_PLACES] = {
  "Thamel Chowk, Kathmandu",
  "Ratna Park Bus Stop, Kathmandu",
  "New Road Gate, Kathmandu",
  "Kalanki Chowk, Kathmandu",
  "Koteshwor Chowk, Kathmandu",
  "Maitighar Mandala, Kathmandu",
  "Balkhu Junction, Kathmandu",
  "Chabahil Chowk, Kathmandu",
  "Gongabu Bus Park, Kathmandu",
  "New Baneshwor Chowk, Kathmandu"
};

WebServer server(80);

bool alertOn = false;
bool cancelled = false;
int stage = 0;
String r1 = "none", r2 = "none";
String location = "";
unsigned long alertTime = 0, pressStart = 0;
bool pressing = false, usedLong = false, pendingComing = false;

void pulse(int pin, int n, int ms = 200) {
  for (int i = 0; i < n; i++) {
    digitalWrite(pin, HIGH); delay(ms);
    digitalWrite(pin, LOW);  delay(ms);
  }
}

void triggerAlert() {
  alertOn = true; cancelled = false; stage = 1;
  r1 = "none"; r2 = "none";
  location = PLACES[random(0, NUM_PLACES)];
  alertTime = millis();
  Serial.println("ALERT sent. Location: " + location);
  pulse(VIB, 1);          // 1 pulse: alert sent
  pulse(BUZ1, 2, 150);    // buzzer 1: alert active
}

void escalate() {
  stage = 2;
  Serial.println("STAGE 2: police alerted");
  pulse(VIB, 3, 120);     // 3 short pulses: Stage 2 sent
}

void cancelAlert() {
  alertOn = false; stage = 0; cancelled = true;
  r1 = "none"; r2 = "none"; location = "";
  Serial.println("Alert CANCELLED (false alarm)");
  digitalWrite(VIB, HIGH); delay(600); digitalWrite(VIB, LOW);   // 1 long pulse
}

void resetAll() {
  alertOn = false; cancelled = false; stage = 0;
  r1 = "none"; r2 = "none"; location = "";
  digitalWrite(VIB, LOW); digitalWrite(BUZ1, LOW); digitalWrite(BUZ2, LOW);
}

// ---------- Web page (same page for all phones, role decided by URL) ----------
const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Panic Alert</title>
<style>
body{font-family:Arial;text-align:center;margin:0;padding:20px;background:#e8f5e9;color:#222}
body.alert{background:#c62828;color:#fff}
body.cancel{background:#fff8e1;color:#222}
h1{font-size:30px;margin-top:40px}
#timer{font-size:22px;margin:10px}
button{font-size:20px;padding:15px 25px;margin:8px;border:0;border-radius:10px}
.go{background:#2e7d32;color:#fff}.no{background:#555;color:#fff}
.sm{font-size:14px;padding:8px 14px}
</style></head><body id="b">
<h2 id="role"></h2>
<h1 id="msg">Waiting for alerts...</h1>
<div id="timer"></div>
<div id="info"></div>
<div id="btns"></div>
<button class="sm" onclick="enableSound()">Enable sound</button>
<button class="sm" onclick="fetch('/reset')">Reset</button>
<script>
var path=location.pathname, role=path.indexOf('contact2')>=0?2:(path.indexOf('police')>=0?0:1);
var who = role==1 ? 'Your daughter needs help!' : (role==2 ? 'Your sister needs help!' : 'DISPATCH POLICE!');
document.getElementById('role').innerText=role?('Emergency Contact '+role):'Police / Control Center';
var ctx=null, lastShown=false;
function enableSound(){ctx=new (window.AudioContext||window.webkitAudioContext)();beep();}
function beep(){if(!ctx)return;var o=ctx.createOscillator();o.connect(ctx.destination);o.frequency.value=900;o.start();setTimeout(function(){o.stop()},400);}
function act(v){fetch('/'+v+'?c='+role);}
function poll(){
 fetch('/status').then(r=>r.json()).then(s=>{
  var show = role? s.alert==1 : s.stage==2;
  var m=document.getElementById('msg'), i=document.getElementById('info'), b=document.getElementById('btns'), t=document.getElementById('timer');
  document.body.className = show?'alert':(s.cancel==1?'cancel':'');
  if(show){
    m.innerText = role? ('PANIC ALERT! ' + who) : 'STAGE 2 - DISPATCH POLICE!';
    t.innerText = 'Time since alert: '+s.t+' s';
    i.innerHTML='<b>Location: '+s.loc+'</b><br>Stage: '+s.stage+'<br>Contact 1: '+s.r1+'<br>Contact 2: '+s.r2;
    b.innerHTML = role? '<button class="go" onclick="act(\'coming\')">I am coming</button><button class="no" onclick="act(\'cannot\')">Cannot help</button>' : '';
    if(!lastShown){beep(); if(navigator.vibrate)navigator.vibrate([500,200,500]);}
    else beep();
  } else if(s.cancel==1){
    m.innerText='False alarm - alert cancelled by user';
    t.innerText=''; i.innerHTML=''; b.innerHTML='';
  } else {
    m.innerText = (!role && s.alert==1)?'Stage 1 active (contacts alerted)':'Waiting for alerts...';
    t.innerText = (!role && s.alert==1)?('Time since alert: '+s.t+' s'):'';
    i.innerHTML=''; b.innerHTML='';
  }
  lastShown=show;
 }).catch(e=>{});
}
setInterval(poll,1000);poll();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  pinMode(BTN, INPUT_PULLUP);
  pinMode(VIB, OUTPUT); pinMode(BUZ1, OUTPUT); pinMode(BUZ2, OUTPUT);
  randomSeed(esp_random());

  if (USE_AP) {
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.print("AP IP: "); Serial.println(WiFi.softAPIP());
  } else {
    WiFi.begin(STA_SSID, STA_PASS);
    while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
    Serial.print("\nIP: "); Serial.println(WiFi.localIP());
  }

  server.on("/",         []() { server.send_P(200, "text/html", PAGE); });
  server.on("/contact1", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/contact2", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/police",   []() { server.send_P(200, "text/html", PAGE); });

  server.on("/status", []() {
    unsigned long secs = alertOn ? (millis() - alertTime) / 1000 : 0;
    String j = "{\"alert\":" + String(alertOn ? 1 : 0) +
               ",\"stage\":" + String(stage) +
               ",\"cancel\":" + String(cancelled ? 1 : 0) +
               ",\"t\":" + String(secs) +
               ",\"r1\":\"" + r1 + "\",\"r2\":\"" + r2 +
               "\",\"loc\":\"" + location + "\"}";
    server.send(200, "application/json", j);
  });

  server.on("/coming", []() {
    if (server.arg("c") == "1") r1 = "coming";
    else if (server.arg("c") == "2") r2 = "coming";
    pendingComing = true;
    server.send(200, "text/plain", "ok");
  });

  server.on("/cannot", []() {
    if (server.arg("c") == "1") r1 = "cannot";
    else if (server.arg("c") == "2") r2 = "cannot";
    server.send(200, "text/plain", "ok");
  });

  server.on("/reset", []() { resetAll(); server.send(200, "text/plain", "ok"); });

  server.begin();
  Serial.println("Server started. Hold the button 2 seconds to send an alert.");
}

void loop() {
  server.handleClient();

  // ----- Button handling -----
  if (digitalRead(BTN) == LOW) {
    if (!pressing) { pressing = true; pressStart = millis(); usedLong = false; }
    if (!usedLong && !alertOn && millis() - pressStart >= LONG_PRESS) {
      usedLong = true;
      triggerAlert();
    }
  } else if (pressing) {
    pressing = false;
    unsigned long held = millis() - pressStart;
    if (!usedLong && alertOn && stage == 1 && held > 50) {
      if (millis() - alertTime < CANCEL_MS) cancelAlert();   // within 10 s = false alarm
      else escalate();                                       // later = go to police
    }
  }

  // ----- Someone replied "I am coming" -----
  if (pendingComing && alertOn) {
    pendingComing = false;
    pulse(VIB, 2);          // user feels 2 pulses: help is coming
    pulse(BUZ2, 2, 150);    // buzzer 2: help is coming
  }

  // ----- Both contacts said "Cannot help" -> Stage 2 immediately -----
  if (alertOn && stage == 1 && r1 == "cannot" && r2 == "cannot") {
    escalate();
  }

  // ----- Nobody replied "coming" in 60 s -> Stage 2 -----
  if (alertOn && stage == 1 && r1 != "coming" && r2 != "coming" &&
      millis() - alertTime > WAIT_MS) {
    escalate();
  }
}
