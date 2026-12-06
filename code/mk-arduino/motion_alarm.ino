const byte PIR_PIN = 2;      // sensor OUT, an interrupt pin
const byte BUZZER_PIN = 8;   // active buzzer
const byte LED_PIN = 7;      // LED through 220 ohms
const unsigned long COOLDOWN_MS = 10000;  // quiet time after an alarm
volatile bool motion = false;  // set by the interrupt
unsigned long lastAlarm = 0;   // time of the last alarm

void onMotion() {
  motion = true;             // only raise a flag, keep it short
}

void setup() {
  pinMode(PIR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  Serial.begin(9600);
  delay(60000);              // sensor warm-up, 60 s
  attachInterrupt(digitalPinToInterrupt(PIR_PIN), onMotion, RISING);
}

void loop() {
  if (motion) {
    motion = false;          // clear the flag
    if (millis() - lastAlarm >= COOLDOWN_MS) {
      lastAlarm = millis();  // remember this alarm
      digitalWrite(LED_PIN, HIGH);
      digitalWrite(BUZZER_PIN, HIGH);
      delay(1000);           // beep for 1 s
      digitalWrite(BUZZER_PIN, LOW);
      Serial.println("Motion!");
    }
  }
  if (millis() - lastAlarm > 5000UL) digitalWrite(LED_PIN, LOW);
}
