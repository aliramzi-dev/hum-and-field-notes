#include <Servo.h>

const byte ROWS[4] = {2, 3, 4, 5};   // keypad rows: outputs
const byte COLS[4] = {6, 7, 8, 9};   // keypad columns: inputs
const char KEYS[4][4] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
const char SECRET[] = "4271";        // the stored code
const byte SERVO_PIN = 10;
const byte LED_PIN = 12;

Servo lockServo;
char entry[5];                       // keys typed so far
byte count = 0;
byte wrong = 0;                      // wrong tries in a row

char readKey() {
  for (byte r = 0; r < 4; r++) {
    digitalWrite(ROWS[r], LOW);      // pull one row low
    for (byte c = 0; c < 4; c++) {
      if (digitalRead(COLS[c]) == LOW) {   // a pressed key joins them
        delay(30);                   // debounce
        while (digitalRead(COLS[c]) == LOW) {}   // wait for release
        digitalWrite(ROWS[r], HIGH);
        return KEYS[r][c];
      }
    }
    digitalWrite(ROWS[r], HIGH);
  }
  return 0;                          // nothing pressed
}

void setup() {
  for (byte i = 0; i < 4; i++) {
    pinMode(ROWS[i], OUTPUT);
    digitalWrite(ROWS[i], HIGH);
    pinMode(COLS[i], INPUT_PULLUP);  // idle HIGH
  }
  pinMode(LED_PIN, OUTPUT);
  lockServo.attach(SERVO_PIN, 1000, 2000);   // 1 ms to 2 ms pulses
  lockServo.write(0);                // locked
}

void loop() {
  char k = readKey();
  if (k == 0) return;
  if (k == '#') {                    // # means enter
    entry[count] = 0;
    if (strcmp(entry, SECRET) == 0) {
      wrong = 0;
      lockServo.write(90);           // 1.5 ms pulse: open
      delay(5000);
      lockServo.write(0);            // 1 ms pulse: locked again
    } else {
      wrong++;
      if (wrong >= 3) {              // lockout
        digitalWrite(LED_PIN, HIGH);
        delay(30000);
        digitalWrite(LED_PIN, LOW);
        wrong = 0;
      }
    }
    count = 0;
  } else if (count < 4) {
    entry[count++] = k;
  }
}
