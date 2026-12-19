
// ==========================================
// Lifehackstogo
// SMART RADAR 2027 - FINAL VERSION V3
// ==========================================

#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

#define TRIG       25
#define ECHO       34
#define SERVO_PIN  26
#define GREEN      16
#define YELLOW     17
#define RED        18
#define BUZZER     27

WebServer server(80);
Servo radarServo;

const int MAX_DISTANCE = 25;
const int MIN_ANGLE = 15;
const int MAX_ANGLE = 165;

const unsigned long SCAN_INTERVAL = 65;
const unsigned long ALARM_HOLD = 1800;

int angle = MIN_ANGLE;
int measuredAngle = MIN_ANGLE;
int direction = 1;

float distance = -1;
float alarmDistance = -1;

bool scanning = true;
bool sound = true;

unsigned long lastScan = 0;
unsigned long lastDetection = 0;
unsigned long scanID = 0;

// ==========================================
// TABLET WEB INTERFACE
// ==========================================

const char page[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html>
<head>

<meta charset="UTF-8">

<meta name="viewport"
content="width=device-width,initial-scale=1">

<title>SMART RADAR 2027</title>

<style>

* {
  box-sizing:border-box;
}

body {
  background:#030d08;
  color:#65ff9a;
  font-family:Arial,sans-serif;
  text-align:center;
  margin:8px;
}

h1 {
  font-size:clamp(22px,4vw,36px);
  margin:8px;
  letter-spacing:2px;
}

.subtitle {
  color:#83bd99;
  font-size:13px;
  letter-spacing:2px;
  margin-bottom:12px;
}

.panels {
  display:flex;
  width:100%;
  max-width:1200px;
  margin:auto;
  gap:12px;
}

.panel {
  flex:1;
  min-width:0;
  background:#071b12;
  border:1px solid #286744;
  border-radius:14px;
  padding:10px;
}

.panelTitle {
  font-size:clamp(12px,2vw,20px);
  font-weight:bold;
  letter-spacing:2px;
}

canvas {
  display:block;
  width:100%;
}

.value {
  font-size:clamp(18px,3vw,30px);
  font-weight:bold;
  padding:5px;
}

.lamps {
  display:grid;
  grid-template-columns:repeat(4,1fr);
  width:100%;
  max-width:1200px;
  margin:22px auto;
  gap:10px;
  align-items:center;
}

.lamp {
  width:clamp(45px,8vw,85px);
  height:clamp(45px,8vw,85px);
  border-radius:50%;
  background:#26382d;
  margin:0 auto 10px;
  border:3px solid #476050;
  position:relative;
}

.lamp::after {
  content:"";
  position:absolute;
  top:12%;
  left:18%;
  width:35%;
  height:22%;
  border-radius:50%;
  background:rgba(255,255,255,.25);
}

.indicator {
  text-align:center;
  font-size:clamp(12px,2vw,20px);
  font-weight:bold;
}

#speaker {
  width:clamp(55px,10vw,110px);
  height:clamp(45px,8vw,85px);
  display:flex;
  align-items:center;
  justify-content:center;
  margin:0 auto 10px;
  color:#42594b;
}

#speaker svg {
  width:100%;
  height:100%;
}

#speaker.active {
  color:#ff9500;
  filter:drop-shadow(0 0 8px #ff9500);
}

#speaker .waves {
  opacity:.15;
}

#speaker.active .waves {
  opacity:1;
}

#status {
  max-width:1200px;
  margin:10px auto;
  padding:12px;
  font-size:clamp(18px,3vw,28px);
  font-weight:bold;
  border:2px solid #286744;
  border-radius:10px;
  letter-spacing:2px;
}

button {
  background:#123923;
  color:#9affba;
  border:1px solid #55ff88;
  border-radius:8px;
  padding:12px 22px;
  margin:5px;
  font-size:16px;
  font-weight:bold;
}

button:active {
  background:#287044;
}

footer {
  color:#65ff9a;
  font-size:15px;
  font-weight:bold;
  letter-spacing:2px;
  margin:14px;
}

</style>
</head>

<body>

<h1>SMART RADAR 2027</h1>

<div class="subtitle">
LIVE OBJECT TRACKING SYSTEM
</div>

<div class="panels">

  <div class="panel">

    <div class="panelTitle">
      LIVE RADAR
    </div>

    <canvas id="rad"
      width="500" height="320">
    </canvas>

    <div class="value" id="ang">
      ANGLE: ---
    </div>

  </div>

  <div class="panel">

    <div class="panelTitle">
      PROXIMITY METER
    </div>

    <canvas id="meter"
      width="500" height="320">
    </canvas>

    <div class="value" id="dist">
      NO TARGET
    </div>

  </div>

</div>

<div class="lamps">

  <div class="indicator">
    <div class="lamp" id="g"></div>
    <span style="color:#39ff74">
      SAFE
    </span>
  </div>

  <div class="indicator">
    <div class="lamp" id="y"></div>
    <span style="color:#ff9500">
      DETECTED
    </span>
  </div>

  <div class="indicator">
    <div class="lamp" id="r"></div>
    <span style="color:#ff3939">
      WARNING
    </span>
  </div>

  <div class="indicator">

    <div id="speaker">

      <svg viewBox="0 0 100 80">

        <path
          d="M5 28 H22 L45 8 V72 L22 52 H5 Z"
          fill="currentColor"/>

        <g class="waves"
           fill="none"
           stroke="currentColor"
           stroke-width="5"
           stroke-linecap="round">

          <path d="M56 25 Q72 40 56 55"/>
          <path d="M68 15 Q94 40 68 65"/>
          <path d="M80 5 Q115 40 80 75"/>

        </g>

      </svg>

    </div>

    BUZZER

  </div>

</div>

<div id="status">
CONNECTING...
</div>

<button onclick="fetch('/start')">
START
</button>

<button onclick="fetch('/stop')">
STOP
</button>

<button onclick="points=[]">
CLEAR
</button>

<button id="sound"
onclick="fetch('/buzzer')">
BUZZER ON
</button>

<footer>
Lifehackstogo
</footer>

<script>

const rad = document
  .getElementById('rad')
  .getContext('2d');

const m = document
  .getElementById('meter')
  .getContext('2d');

let data = {
  angle:15,
  distance:-1,
  alarm:-1,
  running:false
};

let points = [];
let last = -1;
let needle = 30;
let connected = false;

// ==========================================
// COLORS
// ==========================================

function col(d) {

  if(d < 0 || d > 25)
    return '#39ff74';

  if(d >= 15)
    return '#ff9500';

  return '#ff3939';
}

// ==========================================
// VIRTUAL LED
// ==========================================

function lamp(id,on,c) {

  const e = document.getElementById(id);

  e.style.background =
    on ? c : '#26382d';

  e.style.borderColor =
    on ? c : '#476050';

  e.style.boxShadow =
    on
    ? '0 0 25px '+c+',0 0 45px '+c
    : 'none';
}

// ==========================================
// RECEIVE LIVE DATA
// ==========================================

async function update() {

  try {

    const response = await fetch('/data', {
      cache:'no-store'
    });

    data = await response.json();

    connected = true;

    if(data.id !== last) {

      last = data.id;

      if(data.running &&
         data.distance >= 2 &&
         data.distance <= 25) {

        points.push({
          a:data.angle,
          d:data.distance,
          t:Date.now()
        });
      }
    }

    // Actual ESP32 output states

    lamp('g',data.g,'#39ff74');
    lamp('y',data.y,'#ff9500');
    lamp('r',data.r,'#ff3939');

    document.getElementById('speaker')
      .classList.toggle(
        'active',data.beep
      );

    // Angle display

    document.getElementById('ang')
      .textContent =
      'ANGLE: '+data.angle+'°';

    // Distance display

    const dist = document
      .getElementById('dist');

    dist.textContent =
      !data.running ? 'STOPPED' :
      data.alarm < 0 ? 'NO TARGET' :
      data.alarm.toFixed(1)+' cm';

    dist.style.color = col(data.alarm);

    // Status

    let status = 'SYSTEM SAFE';
    let color = '#39ff74';

    if(!data.running) {

      status = 'STOPPED';
      color = '#999999';
    }

    else if(data.alarm >= 15) {

      status = 'OBJECT DETECTED';
      color = '#ff9500';
    }

    else if(data.alarm >= 5) {

      status = 'PROXIMITY WARNING';
      color = '#ff3939';
    }

    else if(data.alarm >= 0) {

      status = 'CRITICAL DISTANCE';
      color = '#ff0000';
    }

    const s = document
      .getElementById('status');

    s.textContent = status;
    s.style.color = color;
    s.style.borderColor = color;
    s.style.background = color+'18';

    s.style.boxShadow =
      data.running &&
      data.alarm >= 0 &&
      data.alarm < 5 &&
      data.r
      ? '0 0 25px #ff0000'
      : 'none';

    document.getElementById('sound')
      .textContent =
      data.sound
      ? 'BUZZER ON'
      : 'BUZZER OFF';

  } catch(e) {

    connected = false;

    const s = document
      .getElementById('status');

    s.textContent = 'CONNECTION LOST';
    s.style.color = '#999999';
    s.style.borderColor = '#555555';
    s.style.background = 'transparent';
    s.style.boxShadow = 'none';

    lamp('g',false,'');
    lamp('y',false,'');
    lamp('r',false,'');

    document.getElementById('speaker')
      .classList.remove('active');

    document.getElementById('dist')
      .textContent = '---';

    document.getElementById('ang')
      .textContent = 'ANGLE: ---';
  }

  setTimeout(update,40);
}

// ==========================================
// DRAWING FUNCTION
// ==========================================

function line(c,x,y,X,Y,color,w=1) {

  c.strokeStyle = color;
  c.lineWidth = w;

  c.beginPath();
  c.moveTo(x,y);
  c.lineTo(X,Y);
  c.stroke();
}

// ==========================================
// RADAR GRAPHICS
// ==========================================

function draw() {

  const x = 250;
  const y = 275;
  const R = 220;

  const now = Date.now();

  rad.clearRect(0,0,500,320);

  rad.font = '13px monospace';
  rad.textAlign = 'left';

  // Distance rings: 5-25 cm

  for(let d=5; d<=25; d+=5) {

    rad.strokeStyle = '#286744';
    rad.lineWidth = 1;

    rad.beginPath();

    rad.arc(
      x,y,R*d/25,
      Math.PI,2*Math.PI
    );

    rad.stroke();

    rad.fillStyle = '#78bd92';

    rad.fillText(
      d+' cm',
      x+5,
      y-R*d/25+15
    );
  }

  // Angle lines

  for(let a=0; a<=180; a+=30) {

    const q = a*Math.PI/180;

    line(
      rad,x,y,
      x+R*Math.cos(q),
      y-R*Math.sin(q),
      '#286744'
    );

    rad.fillStyle = '#65ff9a';

    rad.fillText(
      a+'°',
      x+(R+10)*Math.cos(q)-10,
      y-(R+10)*Math.sin(q)
    );
  }

  // Scanning beam

  const q = data.angle*Math.PI/180;

  if(connected && data.running) {

    rad.fillStyle = '#39ff7425';

    rad.beginPath();
    rad.moveTo(x,y);

    rad.arc(
      x,y,R,
      -q-.12,
      -q+.12
    );

    rad.closePath();
    rad.fill();

    rad.shadowColor = '#39ff74';
    rad.shadowBlur = 12;

    line(
      rad,x,y,
      x+R*Math.cos(q),
      y-R*Math.sin(q),
      '#55ff88',3
    );

    rad.shadowBlur = 0;
  }

  // Object movement trails

  points = points.filter(
    p => now-p.t < 8000
  );

  for(let p of points) {

    const a = p.a*Math.PI/180;
    const r = R*p.d/25;

    rad.globalAlpha =
      1-(now-p.t)/8000;

    rad.fillStyle = col(p.d);
    rad.shadowColor = col(p.d);
    rad.shadowBlur = 10;

    rad.beginPath();

    rad.arc(
      x+r*Math.cos(a),
      y-r*Math.sin(a),
      5,0,Math.PI*2
    );

    rad.fill();
  }

  rad.globalAlpha = 1;
  rad.shadowBlur = 0;

  // Pulsating target

  if(connected &&
     data.running &&
     data.distance >= 2 &&
     data.distance <= 25) {

    const r = R*data.distance/25;

    const px = x+r*Math.cos(q);
    const py = y-r*Math.sin(q);

    rad.strokeStyle = col(data.distance);
    rad.lineWidth = 2;

    rad.beginPath();

    rad.arc(
      px,py,
      12+4*Math.sin(now/100),
      0,Math.PI*2
    );

    rad.stroke();

    rad.fillStyle = col(data.distance);
    rad.font = 'bold 15px monospace';

    rad.fillText(
      data.distance.toFixed(1)+' cm',
      Math.min(px+12,425),
      Math.max(py-12,18)
    );
  }

  // ========================================
  // ANALOG PROXIMITY METER
  // ========================================

  m.clearRect(0,0,500,320);

  // Analog scale: 0-30
  // 25-30 represents no target / safe

  const A = v =>
    Math.PI+v/30*Math.PI;

  // Background arc

  m.strokeStyle = '#26382d';
  m.lineWidth = 28;

  m.beginPath();
  m.arc(x,y,205,Math.PI,2*Math.PI);
  m.stroke();

  // RED / ORANGE / GREEN

  for(let [lo,hi,c] of [

   [0,5,'#ff0000'],
[5,10,'#ff3939'],
[10,25,'#ff9500'],
[25,30,'#22ee55']

  ]) {

    m.strokeStyle = c;
    m.lineWidth = 23;

    m.beginPath();

    m.arc(
      x,y,205,
      A(lo),A(hi)
    );

    m.stroke();
  }

  // Scale marks

  m.font = '18px monospace';
  m.textAlign = 'center';

  for(let v=0; v<=30; v++) {

    const a = A(v);

    line(
      m,

      x+185*Math.cos(a),
      y+185*Math.sin(a),

      x+(v%5===0?166:177)*Math.cos(a),
      y+(v%5===0?166:177)*Math.sin(a),

      '#d5e7db',
      v%5===0?3:1
    );

    if(v%5===0) {

      m.fillStyle = '#d5e7db';

      m.fillText(
        v===30 ? 'SAFE' : v,

        x+143*Math.cos(a),
        y+143*Math.sin(a)+6
      );
    }
  }

  // Smooth needle movement

  const target =
    connected &&
    data.running &&
    data.alarm >= 0
    ? data.alarm
    : 30;

  needle += (target-needle)*.06;

  const a = A(needle);

  // White needle

  m.fillStyle = '#ffffff';
  m.shadowColor = '#ffffff';
  m.shadowBlur = 5;

  m.beginPath();

  m.moveTo(
    x+178*Math.cos(a),
    y+178*Math.sin(a)
  );

  m.lineTo(
    x+5*Math.cos(a+Math.PI/2),
    y+5*Math.sin(a+Math.PI/2)
  );

  m.lineTo(
    x+18*Math.cos(a+Math.PI),
    y+18*Math.sin(a+Math.PI)
  );

  m.lineTo(
    x+5*Math.cos(a-Math.PI/2),
    y+5*Math.sin(a-Math.PI/2)
  );

  m.closePath();
  m.fill();

  m.shadowBlur = 0;

  // Needle center

  m.fillStyle = '#b9c9bf';

  m.beginPath();
  m.arc(x,y,12,0,Math.PI*2);
  m.fill();

  m.fillStyle = '#34483c';

  m.beginPath();
  m.arc(x,y,5,0,Math.PI*2);
  m.fill();

  // Digital value

  m.fillStyle =
    connected && data.running
    ? col(data.alarm)
    : '#66776c';

  m.font = 'bold 28px monospace';

  m.fillText(

    !connected ? 'OFFLINE' :
    !data.running ? 'STOPPED' :
    data.alarm < 0 ? 'SAFE' :
    data.alarm.toFixed(1)+' cm',

    x,310
  );

  requestAnimationFrame(draw);
}

update();
draw();

</script>

</body>
</html>

)HTML";

// ==========================================
// ULTRASONIC SENSOR
// ==========================================

float measureDistance() {

  digitalWrite(TRIG,LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG,HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG,LOW);

  unsigned long duration =
    pulseIn(ECHO,HIGH,3000);

  if(duration == 0)
    return -1;

  float cm = duration*0.0343f/2.0f;

  if(cm < 2 || cm > MAX_DISTANCE)
    return -1;

  return cm;
}

// ==========================================
// LED AND BUZZER CONTROL
// ==========================================

void alarmUpdate() {

  unsigned long n = millis();

  if(!scanning ||
     n-lastDetection > ALARM_HOLD) {

    alarmDistance = -1;
  }

  bool g = false;
  bool y = false;
  bool r = false;
  bool b = false;

  if(scanning) {

    // GREEN: NO OBJECT

    if(alarmDistance < 0) {

      g = true;
    }

    // ORANGE: 20-25 cm

    else if(alarmDistance >= 20) {

      y = true;

      b = n%900 < 150;
    }

    // ORANGE: 15-20 cm

    else if(alarmDistance >= 10) {

      y = true;

      b = n%500 < 150;
    }

    // RED: 10-15 cm

    else if(alarmDistance >= 10) {

      r = true;

      b = n%300 < 120;
    }

    // RED: 5-10 cm

    else if(alarmDistance >= 5) {

      r = true;

      b = n%150 < 80;
    }

    // FLASHING RED: BELOW 5 cm

    else {

      r = n%300 < 150;

      b = true;
    }
  }

  digitalWrite(GREEN,g);
  digitalWrite(YELLOW,y);
  digitalWrite(RED,r);

  digitalWrite(
    BUZZER,b && sound
  );
}

// ==========================================
// JSON BOOLEAN CONVERSION
// ==========================================

String jsonBool(bool b) {

  return b ? "true" : "false";
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  pinMode(TRIG,OUTPUT);
  pinMode(ECHO,INPUT);

  pinMode(GREEN,OUTPUT);
  pinMode(YELLOW,OUTPUT);
  pinMode(RED,OUTPUT);
  pinMode(BUZZER,OUTPUT);

  digitalWrite(GREEN,LOW);
  digitalWrite(YELLOW,LOW);
  digitalWrite(RED,LOW);
  digitalWrite(BUZZER,LOW);

  // Servo

  radarServo.setPeriodHertz(50);

  radarServo.attach(
    SERVO_PIN,500,2400
  );

  radarServo.write(angle);

  // Startup test

  digitalWrite(GREEN,HIGH);
  delay(500);
  digitalWrite(GREEN,LOW);

  digitalWrite(YELLOW,HIGH);
  delay(500);
  digitalWrite(YELLOW,LOW);

  digitalWrite(RED,HIGH);
  delay(500);
  digitalWrite(RED,LOW);

  digitalWrite(BUZZER,HIGH);
  delay(200);
  digitalWrite(BUZZER,LOW);

  // WiFi

  WiFi.mode(WIFI_AP);

  WiFi.softAP(
    "Lifehackstogo-Radar",
    "Radar2027"
  );

  // Webpage

  server.on("/",[]() {

    server.send_P(
      200,"text/html",page
    );
  });

  // Live JSON data

  server.on("/data",[]() {

    String j = "{";

    j += "\"angle\":";
    j += String(measuredAngle);

    j += ",\"distance\":";
    j += String(distance,1);

    j += ",\"alarm\":";
    j += String(alarmDistance,1);

    j += ",\"id\":";
    j += String(scanID);

    j += ",\"running\":";
    j += jsonBool(scanning);

    j += ",\"sound\":";
    j += jsonBool(sound);

    j += ",\"g\":";
    j += jsonBool(digitalRead(GREEN));

    j += ",\"y\":";
    j += jsonBool(digitalRead(YELLOW));

    j += ",\"r\":";
    j += jsonBool(digitalRead(RED));

    j += ",\"beep\":";
    j += jsonBool(digitalRead(BUZZER));

    j += "}";

    server.sendHeader(
      "Cache-Control","no-store"
    );

    server.send(
      200,"application/json",j
    );
  });

  // START

  server.on("/start",[]() {

    scanning = true;
    distance = -1;
    alarmDistance = -1;
    lastScan = millis();

    server.send(
      200,"text/plain","STARTED"
    );
  });

  // STOP

  server.on("/stop",[]() {

    scanning = false;

    distance = -1;
    alarmDistance = -1;

    alarmUpdate();

    server.send(
      200,"text/plain","STOPPED"
    );
  });

  // BUZZER ON/OFF

  server.on("/buzzer",[]() {

    sound = !sound;

    alarmUpdate();

    server.send(
      200,"text/plain",
      sound ? "ON" : "OFF"
    );
  });

  server.begin();

  Serial.println();
  Serial.println("SMART RADAR 2027 V3");
  Serial.println(WiFi.softAPIP());

  lastScan = millis();
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  alarmUpdate();

  server.handleClient();

  if(scanning &&
     millis()-lastScan >= SCAN_INTERVAL) {

    lastScan = millis();

    // Measure current servo position

    measuredAngle = angle;

    distance = measureDistance();

    scanID++;

    // Save valid detection

    if(distance >= 2 &&
       distance <= MAX_DISTANCE) {

      alarmDistance = distance;

      lastDetection = millis();

      Serial.printf(
        "Angle: %d | Distance: %.1f cm\n",
        measuredAngle,distance
      );
    }

    // Move servo

    angle += direction*3;

    if(angle >= MAX_ANGLE) {

      angle = MAX_ANGLE;
      direction = -1;
    }

    if(angle <= MIN_ANGLE) {

      angle = MIN_ANGLE;
      direction = 1;
    }

    radarServo.write(angle);

    alarmUpdate();
  }
}
