#include <WiFi.h>
#include <HTTPClient.h>

// ===== Wi-Fi Settings =====
const char* ssid = "Ezhil";
const char* password = "ezhil123";

// ===== Flask Server Settings =====
const char* serverName = "http://192.168.138.28:5000/update_flow";  // FIXED: Added /update_flow
const char* commandURL = "http://192.168.138.28:5000/get_valve_command";  // NEW: Get commands

// ===== Pin Definitions =====
#define FLOW_SENSOR_PIN 27
#define RELAY_PIN 16

// ===== Flow Sensor Variables =====
volatile int pulseCount = 0;
unsigned long lastTime = 0;
float flowRate = 0.0;
float totalLitres = 0.0;
const float calibrationFactor = 4.5;

// ===== Valve Control =====
bool valveOpen = false;

// ===== Thresholds =====
const float MAX_FLOW_RATE = 20.0;
const float MIN_FLOW_RATE = 0.5;
const float MAX_TOTAL_LITRES = 50;

// ===== Timing =====
unsigned long lastCommandCheck = 0;
const unsigned long COMMAND_CHECK_INTERVAL = 2000; // Check for commands every 2 seconds

// ===== ISR for Flow Sensor =====
void IRAM_ATTR pulseCounter() {
  pulseCount++;
}

// ===== Setup =====
void setup() {
  Serial.begin(115200);
  delay(1000);

  // Wi-Fi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✓ Connected to WiFi!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // Flow sensor
  pinMode(FLOW_SENSOR_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), pulseCounter, FALLING);

  // Relay / Solenoid
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Start valve closed
  
  Serial.println("System Ready!");
}

// ===== Main Loop =====
void loop() {
  // Update flow every 1 second
  unsigned long currentTime = millis();
  if (currentTime - lastTime >= 1000) {
    detachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN));

    // Calculate flow rate (L/min)
    flowRate = ((1000.0 / (currentTime - lastTime)) * pulseCount) / calibrationFactor;

    // Calculate total volume (Litres)
    float flowLitres = (flowRate / 60.0);
    totalLitres += flowLitres;

    pulseCount = 0;
    lastTime = currentTime;
    attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), pulseCounter, FALLING);

    // Safety checks
    if (flowRate > MAX_FLOW_RATE) {
      closeValve();
      Serial.println("⚠ Excessive flow - Valve closed");
    }
    
    if (totalLitres >= MAX_TOTAL_LITRES) {
      closeValve();
      Serial.println("⚠ Max volume reached - Valve closed");
    }

    // Send data to Flask
    sendDataToServer();

    // Debug print
    Serial.print("Flow: ");
    Serial.print(flowRate, 2);
    Serial.print(" L/min | Total: ");
    Serial.print(totalLitres, 2);
    Serial.print(" L | Valve: ");
    Serial.println(valveOpen ? "OPEN" : "CLOSED");
  }

  // Check for valve commands from Flask dashboard
  if (currentTime - lastCommandCheck >= COMMAND_CHECK_INTERVAL) {
    checkValveCommand();
    lastCommandCheck = currentTime;
  }

  delay(10);
}

// ===== Functions =====
void openValve() {
  digitalWrite(RELAY_PIN, HIGH);
  valveOpen = true;
  Serial.println("✓ Valve OPENED");
}

void closeValve() {
  digitalWrite(RELAY_PIN, LOW);
  valveOpen = false;
  Serial.println("✓ Valve CLOSED");
}

void sendDataToServer() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverName);
    http.addHeader("Content-Type", "application/json");

    // FIXED: Changed to match Flask expected format
    String jsonData = "{\"flowRate\": " + String(flowRate, 2) +
                      ", \"totalLitres\": " + String(totalLitres, 2) +
                      ", \"valveStatus\": " + String(valveOpen ? "true" : "false") + "}";

    int httpResponseCode = http.POST(jsonData);

    if (httpResponseCode > 0) {
      Serial.print("✓ Data sent! Response: ");
      Serial.println(httpResponseCode);
    } else {
      Serial.print("✗ Error sending: ");
      Serial.println(httpResponseCode);
    }

    http.end();
  } else {
    Serial.println("✗ WiFi disconnected!");
  }
}

void checkValveCommand() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(commandURL);

    int httpResponseCode = http.GET();

    if (httpResponseCode > 0) {
      String command = http.getString();
      command.trim();

      if (command == "OPEN" && !valveOpen && totalLitres < MAX_TOTAL_LITRES) {
        openValve();
        Serial.println("📱 Dashboard command: OPEN");
      } else if (command == "CLOSE" && valveOpen) {
        closeValve();
        Serial.println("📱 Dashboard command: CLOSE");
      }
    }

    http.end();
  }
}
