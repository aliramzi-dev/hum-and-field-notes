#include <SPI.h>
#include <MFRC522.h>

const byte SS_PIN = 10;
const byte RST_PIN = 9;
const byte LED_PIN = 7;

MFRC522 reader(SS_PIN, RST_PIN);

struct Student {
  byte uid[4];
  const char *name;
  bool present;
};

Student students[] = {
  {{0xDE, 0xAD, 0xBE, 0xEF}, "Sara", false},  // use your card's UID
  {{0x12, 0x34, 0x56, 0x78}, "Ali", false}
};
const byte COUNT = sizeof(students) / sizeof(students[0]);

void setup() {
  Serial.begin(9600);
  SPI.begin();
  reader.PCD_Init();
  pinMode(LED_PIN, OUTPUT);
  Serial.println(F("Tap a card"));
}

void printUID() {
  for (byte i = 0; i < reader.uid.size; i++) {
    if (reader.uid.uidByte[i] < 0x10) Serial.print('0');
    Serial.print(reader.uid.uidByte[i], HEX);
    Serial.print(' ');
  }
}

int findStudent() {
  if (reader.uid.size != 4) return -1;
  for (byte i = 0; i < COUNT; i++) {
    if (memcmp(reader.uid.uidByte, students[i].uid, 4) == 0) return i;
  }
  return -1;
}

void loop() {
  if (!reader.PICC_IsNewCardPresent()) return;
  if (!reader.PICC_ReadCardSerial()) return;

  int n = findStudent();
  Serial.print(millis() / 1000);
  Serial.print(F(" s  UID "));
  printUID();

  if (n < 0) {
    Serial.println(F("UNKNOWN"));
  } else if (students[n].present) {
    Serial.print(students[n].name);
    Serial.println(F(" already marked"));
  } else {
    students[n].present = true;
    Serial.print(students[n].name);
    Serial.println(F(" PRESENT"));
    digitalWrite(LED_PIN, HIGH);
    delay(1000);
    digitalWrite(LED_PIN, LOW);
  }
  reader.PICC_HaltA();
}
