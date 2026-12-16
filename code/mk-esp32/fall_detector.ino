#include <Wire.h>

const int SDA_PIN = 21, SCL_PIN = 22, BUZZER = 27;
const byte MPU = 0x68; // address with AD0 low
const float FREE_G = 0.40, HIT_G = 2.50; // thresholds in g
const unsigned long FREE_MS = 80, WINDOW_MS = 1000, ALARM_MS = 5000;

unsigned long lowStart = 0, armedAt = 0, alarmAt = 0;
bool low = false, armed = false, alarmOn = false;

bool writeReg(byte reg, byte val) {
  Wire.beginTransmission(MPU);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

float readG() {
  Wire.beginTransmission(MPU);
  Wire.write(0x3B); // first acceleration register
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom((int)MPU, 6) != 6) return -1;
  float sum = 0;
  for (int i = 0; i < 3; i++) {
    int hi = Wire.read();
    int lo = Wire.read();
    int16_t raw = (hi << 8) | lo;
    float a = raw / 4096.0; // +-8 g range: 4096 counts = 1 g
    sum += a * a;
  }
  return sqrt(sum); // magnitude in g
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER, OUTPUT);
  Wire.begin(SDA_PIN, SCL_PIN);
  while (!(writeReg(0x6B, 0x00) &&   // wake up
           writeReg(0x1A, 0x01) &&   // filter: 184 Hz
           writeReg(0x1C, 0x10))) {  // range: +-8 g
    Serial.println("MPU6050 not found, check wiring");
    delay(1000);
  }
  Serial.println("Ready");
}

void loop() {
  unsigned long now = millis();
  if (alarmOn) {
    if (now - alarmAt >= ALARM_MS) {
      noTone(BUZZER);
      alarmOn = false;
      Serial.println("Ready");
    }
    return;
  }

  float g = readG();
  if (g < 0) { low = false; armed = false; delay(100); return; }

  if (g < FREE_G) {
    if (!low) { low = true; lowStart = now; }
    if (now - lowStart >= FREE_MS) { armed = true; armedAt = now; }
  } else {
    low = false;
  }

  if (armed && now - armedAt > WINDOW_MS) armed = false;

  if (armed && g > HIT_G) {
    Serial.print("FALL! impact in g: "); Serial.println(g);
    tone(BUZZER, 2500);
    alarmOn = true;
    alarmAt = now;
    armed = false;
    low = false;
  }
  delay(5);
}