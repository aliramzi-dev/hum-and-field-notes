// Phone-controlled LED: a tiny ESP32 web server
#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";
const int LED_PIN = 23;  // IO23 -> 220 ohm -> LED -> GND

WebServer server(80);    // listen on port 80
bool ledOn = false;      // remembers the LED state

void sendPage() {
  String page = "<meta name='viewport' content='width=device-width'>";
  page += ledOn ? "<h1>LED is ON</h1>" : "<h1>LED is OFF</h1>";
  page += "<p><a href='/on'><button>ON</button></a></p>";
  page += "<p><a href='/off'><button>OFF</button></a></p>";
  server.send(200, "text/html", page);
}

void setLed(bool on) {
  ledOn = on;
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  sendPage();
}

void handleOn()  { setLed(true); }
void handleOff() { setLed(false); }

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println(WiFi.localIP());
  server.on("/", sendPage);
  server.on("/on", handleOn);
  server.on("/off", handleOff);
  server.begin();
}

void loop() {
  server.handleClient();   // answer any waiting request
}
