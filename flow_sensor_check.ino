// YF-S201 with ESP32 - Simple Flow Meter Code
// Author: ChatGPT (GPT-5)
// Board: ESP32 Dev Module

volatile int pulseCount = 0;
unsigned long lastTime = 0;
float flowRate = 0.0;
float totalLitres = 0.0;
const float calibrationFactor = 4.5; // Adjust based on your sensor

// Pin where YF-S201 data line is connected
#define FLOW_SENSOR_PIN 27

void IRAM_ATTR pulseCounter() {
  pulseCount++;
}

void setup() {
  Serial.begin(115200);
  pinMode(FLOW_SENSOR_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), pulseCounter, FALLING);

  Serial.println("YF-S201 Water Flow Sensor with ESP32");
  Serial.println("-----------------------------------");
}

void loop() {
  unsigned long currentTime = millis();

  // Calculate every 1 second
  if (currentTime - lastTime >= 1000) {
    detachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN));

    // Calculate flow rate in L/min
    flowRate = ((1000.0 / (currentTime - lastTime)) * pulseCount) / calibrationFactor;

    // Calculate total volume (in litres)
    float flowLitres = (flowRate / 60.0); // L/sec
    totalLitres += flowLitres;

    Serial.print("Flow Rate: ");
    Serial.print(flowRate);
    Serial.print(" L/min\t");

    Serial.print("Total: ");
    Serial.print(totalLitres);
    Serial.println(" L");

    pulseCount = 0;
    lastTime = currentTime;

    attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), pulseCounter, FALLING);
  }
}
