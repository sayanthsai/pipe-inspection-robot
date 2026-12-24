#include <WiFi.h>
#include <ESPAsyncWebServer.h>

// ================= AP MODE =================
const char* ssid = "PipeRobot";
const char* password = "CHANGE_ME_1234";

// ================= MOTOR PINS (L293D) =================
#define IN1 21
#define IN2 19
#define IN3 23
#define IN4 22

// ================= ULTRASONIC =================
#define TRIG_FRONT 26
#define ECHO_FRONT 13

#define TRIG_TOP 14
#define ECHO_TOP 27

// ================= SYSTEM VARIABLES =================
AsyncWebServer server(80);
bool autoMode = false;
int pipeDiameter = 25; // user set
long frontDist = 0;
long topDist = 0;
String statusText = "IDLE";

unsigned long pipeDetectStart = 0;
bool pipeConfirmed = false;

// ================= MOTOR CONTROL =================
void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void forward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void backward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void left() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void right() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

// ================= ULTRASONIC READ =================
long readUltra(int trig, int echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);

  long duration = pulseIn(echo, HIGH, 30000);
  if (duration == 0) return 999;
  return duration * 0.034 / 2;
}

// ================= BEAUTIFUL UI =================
String page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Pipe Inspection Robot</title>

<style>
*{
  box-sizing:border-box;
  margin:0;
  padding:0;
  font-family: "Segoe UI", sans-serif;
}

body{
  background:#0e0f13;
  color:white;
  text-align:center;
}

.header{
  background:#151821;
  padding:18px;
  font-size:24px;
  font-weight:600;
  letter-spacing:1px;
}

.container{
  max-width:900px;
  margin:auto;
  padding:20px;
}

.card{
  background:#171a24;
  padding:20px;
  margin:15px 0;
  border-radius:14px;
  box-shadow:0 6px 20px rgba(0,0,0,0.4);
}

h2{
  margin-bottom:15px;
  font-weight:500;
}

/* MODE BUTTONS */
.mode-btn{
  padding:12px 24px;
  margin:6px;
  border:none;
  border-radius:10px;
  font-size:16px;
  font-weight:600;
  cursor:pointer;
}

.auto{background:#00c853;color:white;}
.manual{background:#2962ff;color:white;}

/* SENSOR CARDS */
.sensor-box{
  display:flex;
  justify-content:center;
  gap:20px;
  flex-wrap:wrap;
}

.sensor{
  background:#0f1320;
  padding:18px;
  border-radius:12px;
  width:160px;
  font-size:18px;
  font-weight:bold;
}

/* D-PAD */
.dpad{
  display:grid;
  grid-template-columns:120px 120px 120px;
  grid-template-rows:80px 80px 80px;
  gap:12px;
  justify-content:center;
}

.ctrl{
  background:#232836;
  border:none;
  border-radius:12px;
  font-size:14px;
  font-weight:bold;
  color:white;
  cursor:pointer;
  transition:0.15s;
}

.ctrl:active{
  background:#3a415a;
  transform:scale(0.95);
}

.stop{
  background:#d50000;
  font-size:15px;
}

input{
  padding:10px;
  font-size:16px;
  border-radius:8px;
  border:none;
  width:120px;
  text-align:center;
}

.setbtn{
  padding:10px 18px;
  border:none;
  border-radius:8px;
  background:#ff9800;
  font-weight:bold;
  cursor:pointer;
  margin-left:10px;
}

.status{
  margin-top:10px;
  font-size:20px;
  font-weight:bold;
  color:#00e5ff;
}
</style>
</head>

<body>

<div class="header">
PIPE INSPECTION ROBOT CONTROL PANEL
</div>

<div class="container">

<div class="card">
<h2>Mode Control</h2>
<button class="mode-btn auto" onclick="fetch('/auto')">AUTO MODE</button>
<button class="mode-btn manual" onclick="fetch('/manual')">MANUAL MODE</button>
</div>

<div class="card">
<h2>Pipe Diameter (cm)</h2>
<input type="number" id="dia" value="25">
<button class="setbtn" onclick="setDia()">SET</button>
</div>

<div class="card">
<h2>Live Sensor Data</h2>
<div class="sensor-box">
  <div class="sensor">
    FRONT<br>
    <span id="front">--</span> cm
  </div>
  <div class="sensor">
    TOP<br>
    <span id="top">--</span> cm
  </div>
</div>
<div class="status" id="status">SYSTEM IDLE</div>
</div>

<div class="card">
<h2>Manual Drive (Hold Button to Move)</h2>

<div class="dpad">
  <div></div>
  <button class="ctrl"
    onmousedown="startCmd('/forward')"
    ontouchstart="startCmd('/forward')"
    onmouseup="stopCmd()"
    ontouchend="stopCmd()">FORWARD</button>
  <div></div>

  <button class="ctrl"
    onmousedown="startCmd('/left')"
    ontouchstart="startCmd('/left')"
    onmouseup="stopCmd()"
    ontouchend="stopCmd()">LEFT</button>

  <button class="ctrl stop"
    onclick="fetch('/stop')">STOP</button>

  <button class="ctrl"
    onmousedown="startCmd('/right')"
    ontouchstart="startCmd('/right')"
    onmouseup="stopCmd()"
    ontouchend="stopCmd()">RIGHT</button>

  <div></div>
  <button class="ctrl"
    onmousedown="startCmd('/backward')"
    ontouchstart="startCmd('/backward')"
    onmouseup="stopCmd()"
    ontouchend="stopCmd()">BACKWARD</button>
  <div></div>
</div>

</div>

</div>

<script>
function setDia(){
  let d=document.getElementById("dia").value;
  fetch("/setDia?d="+d);
}

function startCmd(cmd){
  fetch(cmd);
}

function stopCmd(){
  fetch('/stop');
}

// Live sensor refresh
setInterval(()=>{
 fetch('/data')
 .then(res=>res.json())
 .then(data=>{
   document.getElementById("front").innerText=data.front;
   document.getElementById("top").innerText=data.top;
   document.getElementById("status").innerText=data.status;
 });
},500);
</script>

</body>
</html>
)rawliteral";
// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  stopMotors();

  pinMode(TRIG_FRONT, OUTPUT);
  pinMode(ECHO_FRONT, INPUT);
  pinMode(TRIG_TOP, OUTPUT);
  pinMode(ECHO_TOP, INPUT);

  WiFi.softAP(ssid, password);
  Serial.print("Connect to: ");
  Serial.println(ssid);
  Serial.print("Open: http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", page);
  });

  server.on("/auto", HTTP_GET, [](AsyncWebServerRequest *request){
    autoMode = true;
    request->send(200, "text/plain", "AUTO ON");
  });

  server.on("/manual", HTTP_GET, [](AsyncWebServerRequest *request){
    autoMode = false;
    stopMotors();
    request->send(200, "text/plain", "MANUAL ON");
  });

  server.on("/forward", HTTP_GET, [](AsyncWebServerRequest *request){
    if(!autoMode) forward();
    request->send(200, "text/plain", "F");
  });

  server.on("/backward", HTTP_GET, [](AsyncWebServerRequest *request){
    if(!autoMode) backward();
    request->send(200, "text/plain", "B");
  });

  server.on("/left", HTTP_GET, [](AsyncWebServerRequest *request){
    if(!autoMode) left();
    request->send(200, "text/plain", "L");
  });

  server.on("/right", HTTP_GET, [](AsyncWebServerRequest *request){
    if(!autoMode) right();
    request->send(200, "text/plain", "R");
  });

  server.on("/stop", HTTP_GET, [](AsyncWebServerRequest *request){
    stopMotors();
    request->send(200, "text/plain", "S");
  });

  server.on("/setDia", HTTP_GET, [](AsyncWebServerRequest *request){
    if(request->hasParam("d")){
      pipeDiameter = request->getParam("d")->value().toInt();
    }
    request->send(200, "text/plain", "Diameter Set");
  });

  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
    String json = "{\"front\":"+String(frontDist)+",\"top\":"+String(topDist)+",\"status\":\""+statusText+"\"}";
    request->send(200, "application/json", json);
  });

  server.begin();
}

// ================= MAIN AUTO LOGIC =================
void loop() {
  frontDist = readUltra(TRIG_FRONT, ECHO_FRONT);
  delay(50);
  topDist = readUltra(TRIG_TOP, ECHO_TOP);

  if (autoMode) {
    // FRONT OBSTACLE (Highest Priority)
    if (frontDist < 10) {
      statusText = "🚧 Obstacle Detected - Reversing";
      backward();
      delay(10000);
      stopMotors();
    }
    // PIPE DETECTION (Top Sensor < Diameter)
    else if (topDist < pipeDiameter) {
      if (!pipeConfirmed) {
        pipeDetectStart = millis();
        pipeConfirmed = true;
      }

      if (millis() - pipeDetectStart >= 5000) {
        statusText = "🟢 Inside Pipe - Moving Forward";
        forward();
      } else {
        statusText = "⏳ Pipe Detected - Waiting 5s";
        stopMotors();
      }
    }
    // OUTSIDE PIPE
    else {
      statusText = "🔴 Outside Pipe - Stopped";
      pipeConfirmed = false;
      stopMotors();
    }
  }

  delay(100);
}
