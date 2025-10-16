/*
 * This ESP32 code is created by esp32io.com
 *
 * This ESP32 code is released in the public domain
 *
 * For more detail (instruction and wiring diagram), visit https://esp32io.com/tutorials/esp32-water-liquid-valve
 */

#define RELAY_PIN 16 // ESP32 pin GPIO16, which connects to the water valve via the relay

// the setup function runs once when you press reset or power the board
void setup() {
  // initialize digital pin A5 as an output.
  pinMode(RELAY_PIN, OUTPUT);
  Serial.begin(115200);
}

// the loop function runs over and over again forever
void loop() {
  digitalWrite(RELAY_PIN, HIGH); // open valve 5 seconds
  Serial.println("RELAY OPEN");
  delay(5000);
  digitalWrite(RELAY_PIN, LOW);  // close valve 5 seconds
  Serial.println("RELAY CLOSE");
  delay(5000);
}
