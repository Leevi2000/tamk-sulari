/*
 * 3x4 Matrix Keypad Test — ESP32
 *
 * Wiring:
 *   Columns 1-3 -> GPIO 4, 5, 6
 *   Rows    1-4 -> GPIO 7, 15, 16, 17
 *
 * Requires the "Keypad" library by Mark Stanley / Alexander Brevig.
 * Install via Arduino IDE: Tools -> Manage Libraries -> search "Keypad" -> Install.
 *
 * Opens Serial Monitor at 115200 baud and prints each key as it's pressed.
 */

#include <Keypad.h>

const byte ROWS = 4;
const byte COLS = 3;

// Keypad layout
char keys[ROWS][COLS] = {
  {'1', '2', '3'},
  {'4', '5', '6'},
  {'7', '8', '9'},
  {'*', '0', '#'}
};

// Row pins: row1, row2, row3, row4
byte rowPins[ROWS] = {7, 15, 16, 17};

// Column pins: col1, col2, col3
byte colPins[COLS] = {4, 5, 6};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("3x4 keypad test ready. Press a key...");
}

void loop() {
  char key = keypad.getKey();

  if (key) {
    Serial.print("Key pressed: ");
    Serial.println(key);
  }
}