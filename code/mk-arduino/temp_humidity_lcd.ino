#include <Wire.h>                // I2C bus
#include <LiquidCrystal_I2C.h>   // LCD with backpack
#include <DHT.h>                 // DHT sensors

const int DHT_PIN = 2;           // DHT22 data wire
DHT dht(DHT_PIN, DHT22);
LiquidCrystal_I2C lcd(0x27, 16, 2); // address, columns, rows

void setup() {
  dht.begin();
  lcd.init();                    // I2C on A4 and A5
  lcd.backlight();
}

void loop() {
  delay(2000);                   // one reading per 2 s
  float h = dht.readHumidity();
  float t = dht.readTemperature(); // Celsius

  if (isnan(h) || isnan(t)) {    // no valid answer
    lcd.clear();
    lcd.print("Sensor error");
    return;
  }

  lcd.setCursor(0, 0);           // column 0, top row
  lcd.print("Temp:  ");
  lcd.print(t, 1);               // one decimal
  lcd.print((char)223);          // degree sign
  lcd.print("C   ");             // spaces erase leftovers

  lcd.setCursor(0, 1);           // column 0, bottom row
  lcd.print("Humid: ");
  lcd.print(h, 1);
  lcd.print(" %   ");
}
