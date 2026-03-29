#include <WiFi.h>
#include "DHT.h"
#include <WebServer.h>

#define DHTPIN 4        // DHT data pin
#define DHTTYPE DHT11   // or DHT22
#define BUZZER_PIN 5    // Buzzer control pin

DHT dht(DHTPIN, DHTTYPE);
WebServer server(80); // HTTP server on port 80

bool buzzerActive = false;
unsigned long buzzerStartTime = 0;
unsigned long lastBeepToggle = 0;
bool buzzerState = false;

// 🔹 Create your own ESP32 hotspot credentials
const char* ap_ssid = "ESP32_DHT_Server";  // Wi-Fi name (Hotspot)
const char* ap_password = "12345678";      // Minimum 8 chars

void handleRoot() {
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<meta http-equiv='refresh' content='5'>"; // Auto refresh every 5 seconds
  html += "<style>body{font-family:Arial;text-align:center;background:#f5f5f5;color:#333;}h1{color:#2196f3;}div{padding:20px;}</style>";
  html += "</head><body><h1> ESP32 DHT Web Server</h1>";

  if (isnan(temp) || isnan(hum)) {
    html += "<p><b>Error:</b> Failed to read from DHT sensor!</p>";
  } else {
    html += "<div><h2>Temperature: " + String(temp, 1) + " °C</h2>";
    html += "<h2>Humidity: " + String(hum, 1) + " %</h2></div>";
    if (temp < 18.0) {
      html += "<p style='color:red;'> Temperature below 18°C! Buzzer Active!</p>";
    } else {
      html += "<p style='color:green;'>Temperature normal. Buzzer OFF.</p>";
    }
  }

  html += "<p><a href='/'><button>Refresh</button></a></p></body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // 🔹 Start ESP32 in Access Point (Hotspot) mode
  Serial.println("Starting Access Point...");
  WiFi.softAP(ap_ssid, ap_password);

  IPAddress IP = WiFi.softAPIP();
  Serial.print("Access Point started!\nSSID: ");
  Serial.println(ap_ssid);
  Serial.print("Password: ");
  Serial.println(ap_password);
  Serial.print("IP Address: ");
  Serial.println(IP);

  // 🔹 Start Web Server
  server.on("/", handleRoot);
  server.begin();
  Serial.println("Web server started!");
}

void loop() {
  float temp = dht.readTemperature();

  if (!isnan(temp)) {
    // Start buzzer sequence if below threshold
    if (temp < 18.0 && !buzzerActive) {
      buzzerActive = true;
      buzzerStartTime = millis();
      lastBeepToggle = millis();
      buzzerState = true;
      digitalWrite(BUZZER_PIN, HIGH);
      Serial.println("⚠️ Temperature below 18°C! Buzzer active for 30 seconds (beeping)!");
    }

    // Handle beeping every 1 second while active
    if (buzzerActive) {
      if (millis() - lastBeepToggle >= 1000) { // toggle every second
        buzzerState = !buzzerState;
        digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
        lastBeepToggle = millis();
      }

      // Stop buzzer after 30 seconds
      if (millis() - buzzerStartTime >= 30000) {
        digitalWrite(BUZZER_PIN, LOW);
        buzzerActive = false;
        Serial.println("🔕 Buzzer OFF after 30 seconds.");
      }
    }

    // Reset buzzer if temperature rises above 18°C
    if (temp >= 18.0 && buzzerActive) {
      digitalWrite(BUZZER_PIN, LOW);
      buzzerActive = false;
      Serial.println("✅ Temperature back to normal. Buzzer OFF.");
    }
  }

  server.handleClient();  // Handle webpage requests
  delay(200);
}
