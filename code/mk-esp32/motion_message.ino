#include <WiFi.h>
#include <HTTPClient.h>

const char* SSID = "YOUR_WIFI";
const char* PASS = "YOUR_PASSWORD";
const char* URL = "http://ntfy.sh/change-this-to-a-long-random-name";

const int PIR_PIN = 27;
const int LED_PIN = 26;
const unsigned long COOLDOWN_MS = 30000; // quiet time after an alert
const unsigned long RETRY_MS = 5000;     // gap between send tries
const unsigned long REJOIN_MS = 10000;   // gap between Wi-Fi tries
const unsigned long WARMUP_MS = 60000;   // let the PIR settle

volatile bool motion = false; // set by the interrupt
bool pending = false;         // an alert is waiting to go out
bool sentOnce = false;        // has any alert gone out yet?
unsigned long eventAt = 0, lastSent = 0, lastTry = 0, lastJoin = 0;

void IRAM_ATTR onMotion() {
  motion = true; // raise a flag, nothing else
}

bool sendAlert() {
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(5000);
  if (!http.begin(URL)) return false;
  http.addHeader("Content-Type", "text/plain");
  unsigned long age = (millis() - eventAt) / 1000;
  int code = http.POST("Motion detected " + String(age) + " s ago");
  http.end();
  Serial.print("HTTP "); Serial.println(code);
  return code >= 200 && code < 300;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT_PULLDOWN);
  pinMode(LED_PIN, OUTPUT);
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, PASS);
  Serial.println("Warming up...");
  delay(WARMUP_MS);
  attachInterrupt(digitalPinToInterrupt(PIR_PIN), onMotion, RISING);
  Serial.println("Armed");
}

void loop() {
  unsigned long now = millis();
  digitalWrite(LED_PIN, digitalRead(PIR_PIN));

  if (motion) {
    motion = false;
    bool cooling = sentOnce && now - lastSent < COOLDOWN_MS;
    if (!pending && !cooling) {
      pending = true;
      eventAt = now;
    }
  }

  if (WiFi.status() != WL_CONNECTED) {
    if (now - lastJoin >= REJOIN_MS) {
      lastJoin = now;
      WiFi.disconnect();
      WiFi.begin(SSID, PASS);
    }
    return;
  }

  if (pending && now - lastTry >= RETRY_MS) {
    lastTry = now;
    if (sendAlert()) {
      pending = false;
      sentOnce = true;
      lastSent = millis();
    }
  }
}