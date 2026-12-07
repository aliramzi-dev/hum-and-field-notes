// Ultrasonic parking sensor
const int TRIG = 9;
const int ECHO = 10;
const int BUZZER = 8;

void setup() {
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(BUZZER, OUTPUT);
}

long readEchoUs() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  return pulseIn(ECHO, HIGH, 30000);
}

void loop() {
  long us = readEchoUs();
  float cm = us * 0.01715;
  if (us == 0 || cm > 100) {
    digitalWrite(BUZZER, LOW);
    delay(100);
  } else if (cm < 10) {
    digitalWrite(BUZZER, HIGH);
    delay(100);
  } else {
    digitalWrite(BUZZER, HIGH);
    delay(50);
    digitalWrite(BUZZER, LOW);
    delay((int)(cm * 5));
  }
}
