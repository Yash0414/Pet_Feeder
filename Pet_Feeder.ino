//yemawo9530@devdigs.com , Password:Virtual123#//
#define BLYNK_TEMPLATE_ID "TMPL3iPHYHLUE"
#define BLYNK_TEMPLATE_NAME "AI Based Fish Feeder"
#define BLYNK_AUTH_TOKEN "mZQzFL7g7qrV43VtPu_qELM03Xz1nxfi"

/*****************  WIFI  (STA MODE)  ******************/
const char* ssidSTA = "Virtual";
const char* passSTA = "Virtual123#";

/*****************  WIFI  (SOFT‑AP)   ******************/
const char* ssidAP  = "Pet_Feeder";
const char* passAP  = "12345678";

/*****************  INCLUDES  **************************/
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>
#include <Preferences.h>

/*****************  SERVO SET‑UP  **********************/
const int servoPin   = 15;
const int pwmChannel = 9;

/*****************  FEED PARAMETERS  *******************/
const unsigned long DEFAULT_FEED_INTERVAL = 1UL * 60UL * 1000UL; // 1 minute default for testing
const unsigned long MIN_FEED_INTERVAL = 1UL * 60UL * 1000UL; // 1 min minimum
const unsigned long MAX_FEED_INTERVAL = 24UL * 60UL * 60UL * 1000UL; // 24 hours maximum

unsigned long feedInterval = DEFAULT_FEED_INTERVAL;
unsigned long lastFeedTime = 0;
unsigned long systemStartTime = 0;
bool manualFeed = false;
bool autoFeedEnabled = true;
int feedCount = 0;

/*****************  SERVO PARAMETERS  ******************/
int servoOpenAngle = 90;
int servoCloseAngle = 0;
unsigned long servoDelay = 700;

/*****************  OBJECTS  ***************************/
AsyncWebServer server(80);
BlynkTimer timer;
Preferences preferences;

/*****************  ENHANCED HTML PAGE  ****************/
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>AI Pet Feeder Control Panel</title>
  <style>
    body {
      text-align: center;
      font-family: Arial, sans-serif;
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      margin: 0;
      padding: 20px;
      color: #333;
      min-height: 100vh;
    }
    .container {
      max-width: 600px;
      margin: 0 auto;
      background: white;
      padding: 30px;
      border-radius: 15px;
      box-shadow: 0 10px 30px rgba(0,0,0,0.2);
    }
    h2 {
      color: #2c3e50;
      margin-bottom: 30px;
    }
    .btn-group {
      margin: 20px 0;
      display: flex;
      flex-wrap: wrap;
      justify-content: center;
    }
    button {
      padding: 15px 25px;
      font-size: 16px;
      margin: 8px;
      border: none;
      border-radius: 8px;
      background: #3498db;
      color: white;
      cursor: pointer;
      transition: all 0.3s ease;
      box-shadow: 0 4px 6px rgba(0,0,0,0.1);
      min-width: 140px;
    }
    button:hover {
      transform: translateY(-2px);
      box-shadow: 0 6px 8px rgba(0,0,0,0.15);
    }
    button:active {
      transform: translateY(0);
    }
    .btn-feed {
      background: #e74c3c;
    }
    .btn-auto {
      background: #2ecc71;
    }
    .btn-stop {
      background: #e67e22;
    }
    .status {
      background: #ecf0f1;
      padding: 20px;
      border-radius: 8px;
      margin: 20px 0;
      text-align: left;
      border-left: 4px solid #3498db;
    }
    .slider-container {
      margin: 25px 0;
      text-align: left;
      background: #f8f9fa;
      padding: 15px;
      border-radius: 8px;
    }
    input[type="range"] {
      width: 100%;
      margin: 15px 0;
      height: 8px;
      border-radius: 4px;
      background: #ddd;
      outline: none;
    }
    .stats {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 15px;
      margin: 25px 0;
    }
    .stat-box {
      background: #f8f9fa;
      padding: 20px;
      border-radius: 8px;
      border-left: 4px solid #3498db;
      text-align: center;
    }
    .stat-box strong {
      display: block;
      margin-bottom: 10px;
      color: #2c3e50;
    }
    .stat-box div {
      font-size: 24px;
      font-weight: bold;
      color: #e74c3c;
    }
    .separator {
      height: 2px;
      background: linear-gradient(90deg, transparent, #3498db, transparent);
      margin: 25px 0;
    }
    .next-feed {
      background: #fff3cd;
      padding: 15px;
      border-radius: 8px;
      margin: 15px 0;
      border-left: 4px solid #ffc107;
    }
    @media (max-width: 480px) {
      .container {
        padding: 15px;
      }
      button {
        min-width: 120px;
        padding: 12px 20px;
        font-size: 14px;
      }
      .stats {
        grid-template-columns: 1fr;
      }
    }
  </style>
</head>
<body>
  <div class="container">
    <h2>🤖 AI Pet Feeder Control Panel</h2>
    
    <div class="btn-group">
      <button class="btn-feed" onclick="feedNow()">🎣 Feed Now</button>
      <button class="btn-auto" onclick="toggleAutoFeed()" id="autoBtn">🔄 Auto Feed: ON</button>
      <button class="btn-stop" onclick="emergencyStop()">🛑 Emergency Stop</button>
    </div>

    <div class="separator"></div>

    <div class="status">
      <h3>📊 System Status</h3>
      <div id="statusText">Loading system status...</div>
    </div>

    <div class="next-feed">
      <strong>⏰ Next Auto Feed In: <span id="nextFeedTimer">--</span> seconds</strong>
    </div>

    <div class="slider-container">
      <label for="intervalSlider"><strong>🕒 Feed Interval: <span id="intervalValue">1</span> minutes</strong></label>
      <input type="range" id="intervalSlider" min="1" max="60" value="1" onchange="updateInterval(this.value)">
      <div style="display: flex; justify-content: space-between; font-size: 12px; color: #666;">
        <span>1min</span>
        <span>60min</span>
      </div>
    </div>

    <div class="stats">
      <div class="stat-box">
        <strong>📈 Total Feeds</strong>
        <div id="feedCount">0</div>
      </div>
      <div class="stat-box">
        <strong>⏰ Last Feed</strong>
        <div id="lastFeed">Never</div>
      </div>
    </div>

    <div class="btn-group">
      <button onclick="rotate(0)">⬇️ Set Close (0°)</button>
      <button onclick="rotate(90)">⬆️ Set Open (90°)</button>
      <button onclick="testServo()">⚙️ Test Servo</button>
    </div>
  </div>

  <script>
    let autoFeedEnabled = true;
    let nextFeedCountdown = 0;
    
    function updateStatus() {
      fetch('/status')
        .then(response => response.json())
        .then(data => {
          // Fix WiFi strength calculation
          let wifiStrength = Math.max(0, Math.min(100, mapRSSI(data.wifiStrength)));
          document.getElementById('statusText').innerHTML = 
            `<strong>IP Address:</strong> ${data.ip}<br>
             <strong>Uptime:</strong> ${Math.round(data.uptime/60000)} minutes<br>
             <strong>WiFi Strength:</strong> ${wifiStrength}%<br>
             <strong>Auto Feed:</strong> ${data.autoFeed ? 'ENABLED' : 'DISABLED'}<br>
             <strong>Feed Interval:</strong> ${data.feedInterval / 60000} minutes`;
          
          document.getElementById('feedCount').textContent = data.feedCount;
          
          // Calculate time since last feed
          const minutesSinceFeed = data.lastFeed > 0 ? 
            Math.round((data.uptime - data.lastFeed) / 60000) : null;
          
          document.getElementById('lastFeed').textContent = minutesSinceFeed !== null ? 
            `${minutesSinceFeed} minutes ago` : 'Never';
            
          const autoStatus = data.autoFeed ? 'ON' : 'OFF';
          document.getElementById('autoBtn').textContent = `🔄 Auto Feed: ${autoStatus}`;
          autoFeedEnabled = data.autoFeed;

          // Update next feed countdown
          if (data.autoFeed && data.lastFeed > 0) {
            const timeSinceLastFeed = data.uptime - data.lastFeed;
            nextFeedCountdown = Math.max(0, Math.round((data.feedInterval - timeSinceLastFeed) / 1000));
            updateNextFeedTimer();
          } else {
            document.getElementById('nextFeedTimer').textContent = '--';
          }
        })
        .catch(error => {
          document.getElementById('statusText').innerHTML = 'Error loading status';
          console.error('Status error:', error);
        });
    }

    function updateNextFeedTimer() {
      const timerElement = document.getElementById('nextFeedTimer');
      if (nextFeedCountdown > 0) {
        timerElement.textContent = nextFeedCountdown;
        nextFeedCountdown--;
        setTimeout(updateNextFeedTimer, 1000);
      } else {
        timerElement.textContent = 'Now!';
        setTimeout(updateStatus, 1000); // Refresh status to update
      }
    }

    // Helper function to map RSSI to percentage
    function mapRSSI(rssi) {
      // RSSI typically ranges from -100 (poor) to -50 (excellent)
      return Math.round(((rssi + 100) / 50) * 100);
    }

    function feedNow() {
      fetch('/feed', { method: 'POST' })
        .then(response => response.text())
        .then(() => {
          showNotification('Feeding in progress...', 'success');
          setTimeout(updateStatus, 2000);
        })
        .catch(error => {
          showNotification('Feed failed!', 'error');
        });
    }

    function toggleAutoFeed() {
      fetch('/auto-feed', { method: 'POST' })
        .then(response => response.text())
        .then(() => {
          setTimeout(updateStatus, 500);
        });
    }

    function emergencyStop() {
      if(confirm('⚠️ Are you sure you want to emergency stop? This will disable auto-feeding.')) {
        fetch('/emergency-stop', { method: 'POST' })
          .then(() => {
            showNotification('Emergency stop activated!', 'warning');
            setTimeout(updateStatus, 500);
          });
      }
    }

    function updateInterval(minutes) {
      document.getElementById('intervalValue').textContent = minutes;
      fetch(`/set-interval?minutes=${minutes}`, { method: 'POST' })
        .then(() => {
          showNotification(`Interval set to ${minutes} minutes`, 'info');
          setTimeout(updateStatus, 1000);
        });
    }

    function rotate(angle) {
      fetch(`/servo?angle=${angle}`)
        .then(() => {
          showNotification(`Servo moved to ${angle}°`, 'info');
        });
    }

    function testServo() {
      rotate(90);
      setTimeout(() => rotate(0), 1000);
      showNotification('Servo test completed', 'info');
    }

    function showNotification(message, type) {
      // Simple notification
      alert(message);
    }

    // Update status every 5 seconds for real-time updates
    setInterval(updateStatus, 5000);
    // Initial load
    updateStatus();
  </script>
</body>
</html>
)rawliteral";

/*****************  HELPER: angle→duty  ****************/
uint16_t angleToDuty(int angle) {
  return map(angle, 0, 180, 1638, 8192);
}

/*****************  PET FEED ACTION  ******************/
void feedFish() {
  Serial.println(F("🐟 AUTO FEED: Feeding Pet..."));
  Blynk.logEvent("pet_feed", "Pet has been fed automatically!");
  
  // Servo operation
  ledcWrite(pwmChannel, angleToDuty(servoOpenAngle));
  delay(servoDelay);
  ledcWrite(pwmChannel, angleToDuty(servoCloseAngle));
  
  feedCount++;
  lastFeedTime = millis();
  
  // Save to preferences
  preferences.putUInt("feedCount", feedCount);
  preferences.putULong("lastFeedTime", lastFeedTime);
  
  // Update Blynk
  Blynk.virtualWrite(V2, feedCount);
  Blynk.virtualWrite(V3, (millis() - lastFeedTime) / 1000); // seconds since last feed
  
  Serial.printf("✅ Feed completed! Total feeds: %d, Next feed in: %lu seconds\n", 
                feedCount, feedInterval / 1000);
}

/*****************  AUTO‑FEED TIMER CALLBACK  **********/
void checkAutoFeed() {
  if (!autoFeedEnabled) {
    return;
  }
  
  unsigned long currentTime = millis();
  unsigned long timeSinceLastFeed = currentTime - lastFeedTime;
  
  // Debug information
  if (currentTime % 10000 == 0) { // Print every 10 seconds
    Serial.printf("🕒 Auto-feed check: Time since last feed: %lu ms, Interval: %lu ms, Auto: %s\n", 
                  timeSinceLastFeed, feedInterval, autoFeedEnabled ? "ON" : "OFF");
  }
  
  if (manualFeed || (timeSinceLastFeed >= feedInterval)) {
    Serial.println("🚀 Triggering auto-feed...");
    feedFish();
    manualFeed = false;
  }
}

/*****************  BLYNK CONTROLS  ********************/
BLYNK_WRITE(V1) { // Manual feed button
  if (param.asInt() == 1) {
    manualFeed = true;
    Serial.println("🎯 Manual feed triggered via Blynk");
    Blynk.logEvent("manual_feed", "Manual feed activated!");
  }
}

BLYNK_WRITE(V4) { // Auto feed toggle
  autoFeedEnabled = param.asInt() == 1;
  preferences.putBool("autoFeed", autoFeedEnabled);
  Blynk.virtualWrite(V5, autoFeedEnabled ? "ENABLED" : "DISABLED");
  Serial.printf("🔄 Auto-feed %s\n", autoFeedEnabled ? "ENABLED" : "DISABLED");
}

BLYNK_WRITE(V6) { // Feed interval slider (minutes)
  int minutes = param.asInt();
  feedInterval = minutes * 60UL * 1000UL; // Convert minutes to milliseconds
  preferences.putULong("feedInterval", feedInterval);
  Blynk.virtualWrite(V7, String(minutes) + " minutes");
  Serial.printf("⏰ Feed interval set to %d minutes\n", minutes);
}

/*****************  SYSTEM STATUS  *********************/
String getSystemStatus() {
  String status = "";
  status += "Uptime: " + String(millis() / 1000) + "s\n";
  status += "WiFi: " + String(WiFi.RSSI()) + "dBm\n";
  status += "Feed Count: " + String(feedCount) + "\n";
  status += "Auto Feed: " + String(autoFeedEnabled ? "ON" : "OFF") + "\n";
  
  unsigned long timeSinceLastFeed = millis() - lastFeedTime;
  if (lastFeedTime > 0) {
    status += "Last Feed: " + String(timeSinceLastFeed / 1000) + "s ago\n";
  } else {
    status += "Last Feed: Never\n";
  }
  
  if (autoFeedEnabled) {
    long nextFeedIn = (feedInterval - timeSinceLastFeed) / 1000;
    if (nextFeedIn > 0) {
      status += "Next Feed: " + String(nextFeedIn) + "s";
    } else {
      status += "Next Feed: Now!";
    }
  } else {
    status += "Next Feed: Disabled";
  }
  return status;
}

/*****************  SET‑UP  ****************************/
void setup() {
  Serial.begin(115200);
  Serial.println(F("\n🚀 AI Pet Feeder Starting..."));
  Serial.println(F("🔧 Testing 1-minute auto-feed interval"));
  
  systemStartTime = millis();

  // Initialize preferences
  preferences.begin("pet-feeder", false);
  feedInterval = preferences.getULong("feedInterval", DEFAULT_FEED_INTERVAL);
  feedCount = preferences.getUInt("feedCount", 0);
  lastFeedTime = preferences.getULong("lastFeedTime", 0);
  autoFeedEnabled = preferences.getBool("autoFeed", true);

  // Force 1-minute interval for testing
  feedInterval = 1 * 60 * 1000; // 1 minute in milliseconds
  preferences.putULong("feedInterval", feedInterval);
  
  Serial.printf("✅ Feed interval set to: %lu ms (%lu seconds)\n", feedInterval, feedInterval/1000);

  /* ---------- PWM for servo ---------- */
  ledcSetup(pwmChannel, 50, 16);
  ledcAttachPin(servoPin, pwmChannel);
  ledcWrite(pwmChannel, angleToDuty(servoCloseAngle));

  /* ---------- Wi‑Fi: AP + STA ---------- */
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(ssidAP, passAP);
  WiFi.begin(ssidSTA, passSTA);
  
  Serial.print(F("📡 Connecting to WiFi"));
  unsigned long wifiTimeout = millis() + 15000;
  while (WiFi.status() != WL_CONNECTED && millis() < wifiTimeout) {
    Serial.print('.');
    delay(300);
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(F("\n✅ WiFi Connected!"));
    Serial.print(F("📶 STA IP: ")); Serial.println(WiFi.localIP());
  } else {
    Serial.println(F("\n❌ WiFi Failed - AP Mode Only"));
  }
  
  Serial.print(F("🌐 AP IP: ")); Serial.println(WiFi.softAPIP());

  /* ---------- Blynk ---------- */
  Blynk.config(BLYNK_AUTH_TOKEN);
  if (Blynk.connect(5000)) {
    Serial.println(F("✅ Blynk Connected"));
  } else {
    Serial.println(F("❌ Blynk Connection Failed"));
  }

  /* ---------- Enhanced Web Server ---------- */
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r) {
    r->send_P(200, "text/html", index_html);
  });

  server.on("/servo", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (r->hasParam("angle")) {
      int angle = constrain(r->getParam("angle")->value().toInt(), 0, 180);
      ledcWrite(pwmChannel, angleToDuty(angle));
      Serial.printf("⚙️ Servo moved to %d°\n", angle);
    }
    r->send(200, "text/plain", "OK");
  });

  server.on("/feed", HTTP_POST, [](AsyncWebServerRequest *r) {
    manualFeed = true;
    Serial.println("🎯 Manual feed triggered via Web");
    r->send(200, "text/plain", "Feeding initiated");
  });

  server.on("/auto-feed", HTTP_POST, [](AsyncWebServerRequest *r) {
    autoFeedEnabled = !autoFeedEnabled;
    preferences.putBool("autoFeed", autoFeedEnabled);
    Serial.printf("🔄 Auto-feed %s via Web\n", autoFeedEnabled ? "ENABLED" : "DISABLED");
    r->send(200, "text/plain", autoFeedEnabled ? "Auto feed enabled" : "Auto feed disabled");
  });

  server.on("/emergency-stop", HTTP_POST, [](AsyncWebServerRequest *r) {
    autoFeedEnabled = false;
    manualFeed = false;
    preferences.putBool("autoFeed", false);
    Serial.println("🛑 Emergency stop activated");
    r->send(200, "text/plain", "Emergency stop activated");
  });

  server.on("/set-interval", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (r->hasParam("minutes")) {
      int minutes = r->getParam("minutes")->value().toInt();
      feedInterval = minutes * 60UL * 1000UL;
      preferences.putULong("feedInterval", feedInterval);
      Blynk.virtualWrite(V6, minutes);
      Serial.printf("⏰ Feed interval set to %d minutes via Web\n", minutes);
    }
    r->send(200, "text/plain", "Interval updated");
  });

  server.on("/status", HTTP_GET, [](AsyncWebServerRequest *r) {
    String json = "{";
    json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
    json += "\"uptime\":" + String(millis()) + ",";
    json += "\"wifiStrength\":" + String(WiFi.RSSI()) + ",";
    json += "\"feedCount\":" + String(feedCount) + ",";
    json += "\"lastFeed\":" + String(lastFeedTime) + ",";
    json += "\"autoFeed\":" + String(autoFeedEnabled ? "true" : "false") + ",";
    json += "\"feedInterval\":" + String(feedInterval);
    json += "}";
    r->send(200, "application/json", json);
  });

  server.begin();
  Serial.println(F("🌐 HTTP server started"));

  /* ---------- Initial Feed ---------- */
  if (feedCount == 0) { // First time setup
    Serial.println("🎣 Performing initial feed...");
    feedFish();
  } else {
    Serial.printf("📊 System resumed. Total feeds: %d, Last feed: %lu seconds ago\n", 
                  feedCount, (millis() - lastFeedTime) / 1000);
  }

  /* ---------- Timers ---------- */
  timer.setInterval(1000L, checkAutoFeed); // Check every 1 second for precise timing
  timer.setInterval(10000L, []() { // Status update every 10 seconds
    Blynk.virtualWrite(V0, getSystemStatus());
  });

  Serial.println(F("\n✅ System Ready!"));
  Serial.printf("🔔 Auto-feed is %s with %lu second interval\n", 
                autoFeedEnabled ? "ENABLED" : "DISABLED", feedInterval/1000);
  Serial.println(F("================================="));
}

/*****************  LOOP  ******************************/
void loop() {
  Blynk.run();
  timer.run();
  
  // Handle millis() overflow (after ~50 days)
  static unsigned long lastOverflowCheck = 0;
  if (millis() - lastOverflowCheck > 86400000UL) {
    if (millis() < lastOverflowCheck) {
      if (lastFeedTime > millis()) {
        lastFeedTime = 0;
        preferences.putULong("lastFeedTime", lastFeedTime);
      }
    }
    lastOverflowCheck = millis();
  }
}