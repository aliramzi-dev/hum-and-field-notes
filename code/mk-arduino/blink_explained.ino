const int LED_PIN = 8;     // LED on D8
const int WAIT_MS = 1000;  // milliseconds

void setup() {
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  delay(WAIT_MS);
  digitalWrite(LED_PIN, LOW);
  delay(WAIT_MS);
}
