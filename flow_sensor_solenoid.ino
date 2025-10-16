// WaterFlow Monitoring System - ESP32 IIoT
// Combines YF-S201 Flow Sensor + Solenoid Valve Control
// Board: ESP32 Dev Module

// Pin Definitions
#define FLOW_SENSOR_PIN 27
#define RELAY_PIN 16

// Flow Sensor Variables
volatile int pulseCount = 0;
unsigned long lastTime = 0;
float flowRate = 0.0;
float totalLitres = 0.0;
const float calibrationFactor = 4.5; // Adjust based on your sensor

// Valve Control Variables
bool valveOpen = false;
unsigned long valveOpenTime = 0;
const unsigned long MAX_OPEN_TIME = 300000; // 5 minutes safety timeout

// Thresholds for automatic control
const float MAX_FLOW_RATE = 20.0; // L/min - adjust as needed
const float MIN_FLOW_RATE = 0.5;  // L/min - detect blockage
const float MAX_TOTAL_LITRES = 50.0; // Auto-shutoff limit

// ISR for pulse counting
void IRAM_ATTR pulseCounter() {
  pulseCount++;
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // Initialize Flow Sensor
  pinMode(FLOW_SENSOR_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), pulseCounter, FALLING);
  
  // Initialize Relay/Valve
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Start with valve closed
  
  Serial.println("\n=================================");
  Serial.println("WaterFlow IIoT Monitoring System");
  Serial.println("=================================");
  Serial.println("Commands:");
  Serial.println("  OPEN  - Open valve");
  Serial.println("  CLOSE - Close valve");
  Serial.println("  RESET - Reset total litres");
  Serial.println("  STATUS - Show current status");
  Serial.println("=================================\n");
}

void loop() {
  // Handle serial commands
  handleSerialCommands();
  
  // Update flow measurements every 1 second
  updateFlowMeasurements();
  
  // Safety checks
  performSafetyChecks();
  
  delay(10); // Small delay for stability
}

void updateFlowMeasurements() {
  unsigned long currentTime = millis();
  
  if (currentTime - lastTime >= 1000) {
    detachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN));
    
    // Calculate flow rate in L/min
    flowRate = ((1000.0 / (currentTime - lastTime)) * pulseCount) / calibrationFactor;
    
    // Calculate total volume (in litres)
    float flowLitres = (flowRate / 60.0); // L/sec
    totalLitres += flowLitres;
    
    // Display readings
    Serial.print("Flow: ");
    Serial.print(flowRate, 2);
    Serial.print(" L/min | Total: ");
    Serial.print(totalLitres, 2);
    Serial.print(" L | Valve: ");
    Serial.println(valveOpen ? "OPEN" : "CLOSED");
    
    pulseCount = 0;
    lastTime = currentTime;
    attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), pulseCounter, FALLING);
  }
}

void handleSerialCommands() {
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    command.toUpperCase();
    
    if (command == "OPEN") {
      openValve();
    } 
    else if (command == "CLOSE") {
      closeValve();
    }
    else if (command == "RESET") {
      totalLitres = 0.0;
      Serial.println("✓ Total litres reset to 0");
    }
    else if (command == "STATUS") {
      printStatus();
    }
    else {
      Serial.println("Unknown command. Use: OPEN, CLOSE, RESET, STATUS");
    }
  }
}

void openValve() {
  digitalWrite(RELAY_PIN, HIGH);
  valveOpen = true;
  valveOpenTime = millis();
  Serial.println("✓ Valve OPENED");
}

void closeValve() {
  digitalWrite(RELAY_PIN, LOW);
  valveOpen = false;
  Serial.println("✓ Valve CLOSED");
}

void performSafetyChecks() {
  if (!valveOpen) return;
  
  // Safety timeout - auto-close after MAX_OPEN_TIME
  if (millis() - valveOpenTime > MAX_OPEN_TIME) {
    closeValve();
    Serial.println("⚠ Safety timeout - Valve auto-closed");
  }
  
  // Check for excessive flow (possible leak)
  if (flowRate > MAX_FLOW_RATE) {
    closeValve();
    Serial.println("⚠ ALERT: Excessive flow detected - Valve closed");
  }
  
  // Auto-shutoff at volume limit
  if (totalLitres >= MAX_TOTAL_LITRES) {
    closeValve();
    Serial.println("⚠ Maximum volume reached - Valve closed");
  }
  
  // Low flow warning (possible blockage) - warning only, don't close
  if (valveOpen && flowRate < MIN_FLOW_RATE && flowRate > 0.1) {
    Serial.println("⚠ WARNING: Low flow detected - possible blockage");
  }
}

void printStatus() {
  Serial.println("\n--- System Status ---");
  Serial.print("Flow Rate: ");
  Serial.print(flowRate, 2);
  Serial.println(" L/min");
  Serial.print("Total Volume: ");
  Serial.print(totalLitres, 2);
  Serial.println(" L");
  Serial.print("Valve State: ");
  Serial.println(valveOpen ? "OPEN" : "CLOSED");
  if (valveOpen) {
    Serial.print("Valve Open Duration: ");
    Serial.print((millis() - valveOpenTime) / 1000);
    Serial.println(" seconds");
  }
  Serial.println("--------------------\n");
}
