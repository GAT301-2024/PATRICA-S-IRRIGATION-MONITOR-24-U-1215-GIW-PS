#include <WiFi.h>
#include <WebServer.h>

// WiFi Credentials
const char* ssid = "MECHA";
const char* password = "12345678";

// Pins
const int waterSensorPin = 34;
const int buzzerPin = 13;

// Web Server on port 80
WebServer server(80);

// Variables 
int waterLevel = 0;
bool alarmState = false;
bool manualSilence = false;  // Track if alarm was manually silenced

void setup() {
  Serial.begin(115200);
  pinMode(buzzerPin, OUTPUT);

  // Connect to WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("Connected! IP: ");
  Serial.println(WiFi.localIP());

  // Start Web Server
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/silence", handleSilence);  // New endpoint for silencing alarm
  server.begin();
}

void loop() {
  server.handleClient();
  
  waterLevel = analogRead(waterSensorPin);
  
  // Trigger buzzer if water detected and not manually silenced
  if (waterLevel > 2000 && !manualSilence) {
    digitalWrite(buzzerPin, HIGH);
    alarmState = true;
  } else {
    digitalWrite(buzzerPin, LOW);
    alarmState = false;
    // Reset silence if water level goes back to normal
    if (waterLevel <= 2000) {
      manualSilence = false;
    }
  }
  
  delay(1000);
}

// Dashboard HTML Page
void handleRoot() {
  String html = R"=====(
  <!DOCTYPE html>
  <html>
  <head>
    <title>PATRICA'S IRRIGATION CONTROL MONITOR</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <script>
      function fetchData() {
        fetch("/data")
          .then(response => response.json())
          .then(data => {
            document.getElementById("waterLevel").innerHTML = data.level;
            document.getElementById("alarmStatus").innerHTML = data.alarm;
            document.getElementById("alarmStatus").className = data.alarm === "ON" ? "alarm-on" : "alarm-off";
            updateWaterLevelBar(data.level);
            // Show/hide silence button based on alarm state
            document.getElementById("silenceBtn").style.display = 
              data.alarm === "ON" ? "block" : "none";
          });
      }
      
      function silenceAlarm() {
        fetch("/silence")
          .then(response => {
            document.getElementById("silenceBtn").style.display = "none";
          });
      }
      
      function updateWaterLevelBar(level) {
        const maxLevel = 4095; // Assuming ESP32 ADC 12-bit resolution
        const percentage = Math.min(100, Math.max(0, (level / maxLevel) * 100));
        document.getElementById("waterLevelBar").style.width = percentage + '%';
      }
      
      setInterval(fetchData, 1000);
    </script>
    <style>
      body { 
        font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; 
        text-align: center; 
        margin: 0;
        padding: 0;
        background-color: #f5f7fa;
        color: #333;
      }
      .container {
        max-width: 800px;
        margin: 40px auto;
        padding: 30px;
        background: white;
        border-radius: 15px;
        box-shadow: 0 5px 15px rgba(0,0,0,0.1);
      }
      h1 {
        color: #2c3e50;
        margin-bottom: 30px;
        font-size: 28px;
      }
      .status-card {
        background: #f8f9fa;
        border-radius: 10px;
        padding: 20px;
        margin: 20px 0;
        box-shadow: 0 2px 5px rgba(0,0,0,0.05);
      }
      .status-label {
        font-size: 18px;
        color: #7f8c8d;
        margin-bottom: 5px;
      }
      .status-value {
        font-size: 24px;
        font-weight: bold;
        color: #2c3e50;
      }
      .alarm-on {
        color: #e74c3c;
        font-weight: bold;
        animation: pulse 1.5s infinite;
      }
      .alarm-off {
        color: #27ae60;
      }
      #silenceBtn {
        padding: 12px 25px;
        background-color: #e74c3c;
        color: white;
        border: none;
        border-radius: 25px;
        font-size: 16px;
        cursor: pointer;
        margin: 20px auto;
        display: none;
        transition: all 0.3s;
        box-shadow: 0 3px 6px rgba(231, 76, 60, 0.3);
      }
      #silenceBtn:hover {
        background-color: #c0392b;
        transform: translateY(-2px);
      }
      @keyframes pulse {
        0% { opacity: 1; }
        50% { opacity: 0.6; }
        100% { opacity: 1; }
      }
      .water-level-bar {
        height: 20px;
        background: #ecf0f1;
        border-radius: 10px;
        margin: 15px 0;
        overflow: hidden;
      }
      .water-level-fill {
        height: 100%;
        background: #3498db;
        width: 0%;
        transition: width 0.5s;
      }
    </style>
  </head>
  <body>
    <div class="container">
      <h1>PATRICA'S IRRIGATION CONTROL MONITOR</h1>
      
      <div class="status-card">
        <div class="status-label">Water Level</div>
        <div class="status-value" id="waterLevel">0</div>
        <div class="water-level-bar">
          <div class="water-level-fill" id="waterLevelBar"></div>
        </div>
      </div>
      
      <div class="status-card">
        <div class="status-label">Alarm Status</div>
        <div class="status-value">
          <span id="alarmStatus" class="alarm-off">OFF</span>
        </div>
      </div>
      
      <button id="silenceBtn" onclick="silenceAlarm()">DISABLE ALARM</button>
    </div>
  </body>
  </html>
  )=====";
  
  server.send(200, "text/html", html);
}

// JSON API for sensor data
void handleData() {
  String json = "{\"level\": " + String(waterLevel) + ", \"alarm\": \"" + (alarmState ? "ON" : "OFF") + "\"}";
  server.send(200, "application/json", json);
}

// Silence alarm endpoint
void handleSilence() {
  manualSilence = true;
  digitalWrite(buzzerPin, LOW);  // Force buzzer off immediately
  alarmState = false;            // Update alarm state
  server.send(200, "text/plain", "Alarm silenced");
}