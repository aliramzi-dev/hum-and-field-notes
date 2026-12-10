// Line follower: 2x TCRT5000 + L298N
const int SENSOR_L = A0;  // left sensor, analog
const int SENSOR_R = A1;  // right sensor, analog
const int ENA = 5;        // left speed (PWM)
const int ENB = 6;        // right speed (PWM)
const int IN1 = 7;        // left direction
const int IN2 = 8;
const int IN3 = 9;        // right direction
const int IN4 = 10;
const int BASE = 150;     // cruising speed, 0-255

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  digitalWrite(IN1, HIGH);  // both wheels forward
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  Serial.begin(9600);
}

void loop() {
  int l = analogRead(SENSOR_L);        // black tape reads high
  int r = analogRead(SENSOR_R);
  int steer = (l - r) / 4;             // swap l and r if it steers away
  int left = constrain(BASE - steer, 0, 255);
  int right = constrain(BASE + steer, 0, 255);
  analogWrite(ENA, left);
  analogWrite(ENB, right);
  Serial.print(l); Serial.print(' '); Serial.print(r); Serial.print(' '); Serial.println(steer);
  delay(10);
}
