#include <Wire.h>
#include "esp_sleep.h"

const uint64_t SLEEP_S = 297;      // seconds asleep between readings
uint8_t addr = 0x76;               // BME280 address (some boards: 0x77)

// RTC memory: these keep their values through deep sleep
RTC_DATA_ATTR uint32_t wakes = 0;
RTC_DATA_ATTR float lastHpa = 0;

void wr(uint8_t reg, uint8_t val) {   // write one sensor register
  Wire.beginTransmission(addr);
  Wire.write(reg); Wire.write(val);
  Wire.endTransmission();
}

bool rd(uint8_t reg, uint8_t *b, uint8_t n) {  // read n registers
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(addr, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) b[i] = Wire.read();
  return true;
}

bool findSensor() {                   // a BME280 answers with chip ID 0x60
  uint8_t id = 0;
  addr = 0x76;
  if (rd(0xD0, &id, 1) && id == 0x60) return true;
  addr = 0x77;
  return rd(0xD0, &id, 1) && id == 0x60;
}

int s16(uint8_t *p) { return (int16_t)(p[0] | p[1] << 8); }
int u16(uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

bool readBME(float &tC, float &hPa, float &rh) {
  uint8_t a[26], h[7], d[8], st = 0;
  if (!rd(0x88, a, 26) || !rd(0xE1, h, 7)) return false;  // factory calibration
  wr(0xF2, 0x01);                     // humidity: 1 sample
  wr(0xF4, 0x25);                     // temp + pressure: 1 sample, forced mode
  delay(15);                          // this measurement takes under 10 ms
  if (!rd(0xF3, &st, 1) || (st & 0x08)) return false;     // still busy
  if (!rd(0xF7, d, 8)) return false;  // raw pressure, temp, humidity
  double P = ((uint32_t)d[0] << 12) | (d[1] << 4) | (d[2] >> 4);
  double T = ((uint32_t)d[3] << 12) | (d[4] << 4) | (d[5] >> 4);
  double H = (d[6] << 8) | d[7];

  // Bosch datasheet formulas: raw numbers -> real units
  double v1 = (T / 16384 - u16(a) / 1024.0) * s16(a + 2);
  double v2 = T / 131072 - u16(a) / 8192.0;
  double tf = v1 + v2 * v2 * s16(a + 4);
  tC = tf / 5120;

  v1 = tf / 2 - 64000;
  v2 = v1 * v1 * s16(a + 16) / 32768 + v1 * s16(a + 14) * 2;
  v2 = v2 / 4 + s16(a + 12) * 65536.0;
  v1 = (s16(a + 10) * v1 * v1 / 524288 + s16(a + 8) * v1) / 524288;
  v1 = (1 + v1 / 32768) * u16(a + 6);
  if (v1 == 0) return false;
  double p = (1048576 - P - v2 / 4096) * 6250 / v1;
  p += (s16(a + 22) * p * p / 2147483648.0 + p * s16(a + 20) / 32768 + s16(a + 18)) / 16;
  hPa = p / 100;

  int h4 = (int8_t)h[3] * 16 + (h[4] & 0x0F);
  int h5 = (int8_t)h[5] * 16 + (h[4] >> 4);
  double x = tf - 76800;
  x = (H - (h4 * 64 + h5 / 16384.0 * x)) * (s16(h) / 65536.0 *
      (1 + (int8_t)h[6] / 67108864.0 * x * (1 + h[2] / 67108864.0 * x)));
  x *= 1 - a[25] * x / 524288;
  rh = constrain(x, 0.0, 100.0);
  return true;
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);                 // SDA = IO21, SCL = IO22
  wakes++;
  float t, p, h;
  if (findSensor() && readBME(t, p, h)) {
    Serial.printf("#%u  %.1f C  %.0f %%  %.1f hPa", (unsigned)wakes, t, h, p);
    if (lastHpa > 0) Serial.printf("  change %+.1f hPa", p - lastHpa);
    Serial.println();
    lastHpa = p;
  } else {
    Serial.println("BME280 read failed: check wiring");
  }
  Serial.printf("awake %lu ms, sleeping %u s\n", millis(), (unsigned)SLEEP_S);
  Serial.flush();                     // finish printing first
  esp_sleep_enable_timer_wakeup(SLEEP_S * 1000000ULL);
  esp_deep_sleep_start();             // the program stops here
}

void loop() {}                        // never reached
