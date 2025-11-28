#include <Keypad.h>

// Define keypad layout
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

// Connect keypad rows and columns to Arduino pins
byte rowPins[ROWS] = {5, 6, 7, 8};    // Adjust as needed
byte colPins[COLS] = {9, 10, 11, 12}; // Adjust as needed

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

void setup() {
  Serial.begin(9600);
  Serial.println("🔢 Keypad Test Started");
  Serial.println("Press keys to see output...");
}

void loop() {
  char key = keypad.getKey();

  if (key) {
    Serial.print("🔘 Key Pressed: ");
    Serial.println(key);
  }
}
