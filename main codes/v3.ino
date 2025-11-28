#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>
#include <MFRC522.h>
#include <SPI.h>
#include <Servo.h>
#include <Wire.h>
#include <Keypad_I2C.h>

// Pin setup
#define RST_PIN 9
#define SS_PIN 10
#define SERVO_PIN 6
#define TRIG_PIN 7
#define ECHO_PIN 8
#define VIBRATOR_PIN 5
#define BUZZER_PIN A0
#define BT_RX 2
#define BT_TX 3

#define KEYPAD_ADDRESS 0x20
LiquidCrystal_I2C lcd(0x27, 20, 4);
SoftwareSerial bt(BT_RX, BT_TX);
MFRC522 rfid(SS_PIN, RST_PIN);
Servo cartDoor;

// Function declarations
void playStartupMelody();
void playRFIDSuccessMelody();
void playPaymentMelody();
void playErrorTone();
void playButtonBeep();
void displayGreeting();
void checkRFID();
void handleKey(char key);
void addItem(const char* code);
void removeItem(const char* code);
void openCart(int baseTime = 5000, int extendTime = 10000);
void showTotal();
void checkout();
void resetSystem();
void checkObstacle();

void playStartupMelody() {
  tone(BUZZER_PIN, 880, 100);   // A5
  delay(120);
  tone(BUZZER_PIN, 988, 100);   // B5
  delay(120);
  tone(BUZZER_PIN, 1046, 150);  // C6
}

void playRFIDSuccessMelody() {
  tone(BUZZER_PIN, 1318, 120);  // E6
  delay(150);
  tone(BUZZER_PIN, 1567, 120);  // G6
}

void playPaymentMelody() {
  tone(BUZZER_PIN, 1046, 100);  // C6
  delay(120);
  tone(BUZZER_PIN, 1318, 150);  // E6
  delay(150);
  tone(BUZZER_PIN, 1760, 200);  // A6
}

void playErrorTone() {
  tone(BUZZER_PIN, 330, 300);   // E4
  delay(100);
  tone(BUZZER_PIN, 262, 300);   // C4
}

void playButtonBeep() {
  tone(BUZZER_PIN, 1000, 30);
}

// Flags and counters
bool authenticated = false, cartOpen = false;
int itemCount = 0;
float total = 0.0;
char input[5] = "";
byte inputPos = 0;
char currentUser[10];

// Keypad setup
const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte rowPins[ROWS] = {0, 1, 2, 3};
byte colPins[COLS] = {4, 5, 6, 7};
Keypad_I2C keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS, KEYPAD_ADDRESS);

// Product data
struct Product {
  const char code[5];
  const char name[16];
  float price;
};
Product items[] = {
  {"1001", "Soya Meat", 150.00},
  {"1002", "Bread", 200.45},
  {"1003", "Sugar 1Kg ", 500.20},
  {"1004", "Cocacola 4ooml", 400.10},
  {"1005", "chocolate", 700.00}
};
const int itemCountTotal = sizeof(items) / sizeof(items[0]);

// Login card UID
const char unlockCard[] = "41355A1A";  

// Payment card UID
const char paymentCard[] = "220A3A03";  

int cartQty[itemCountTotal];  // array to store quantities of each item

String lastBTCode = "";


void setup() {
  playStartupMelody();
  Wire.begin();
  keypad.begin();
  Serial.begin(9600);
  bt.begin(9600);
  lcd.init(); 
  lcd.backlight();
  SPI.begin(); 
  rfid.PCD_Init();
  cartDoor.attach(SERVO_PIN); 
  cartDoor.write(0);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(VIBRATOR_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // Initialize cart quantities to zero
  for (int i = 0; i < itemCountTotal; i++) {
    cartQty[i] = 0;
  }

  lcd.setCursor(3, 0); lcd.print(">>SMART CART<<");
  lcd.setCursor(3, 1); lcd.print("Welcome TO ShopX !");
  lcd.setCursor(3, 3); lcd.print(">>Scan Your Key<<");
}

void displayGreeting() {
  static unsigned long lastUpdate = 0;
  static bool blink = false;

  if (millis() - lastUpdate > 1000) {
    lcd.clear();
    lcd.setCursor(3, 0); lcd.print(">> SMART CART <<");
    lcd.setCursor(2, 1); lcd.print("Welcome to KEELS!");

    lcd.setCursor(2, 2);
    if (blink) {
      lcd.print(">>> SCAN YOUR KEY <<<");
    } else {
      lcd.print("   Scan RFID Card    ");
    }

    blink = !blink;
    lastUpdate = millis();
  }
}

void loop() {
  checkObstacle();
  if (!authenticated) {
    checkRFID();
    return;
  }

  char key = keypad.getKey();
  if (key) handleKey(key);

  if (bt.available()) {
    String btInput = bt.readStringUntil('\n'); // read until newline as String
    btInput.trim();  // remove spaces, \r, etc.
    if (btInput.length() == 4) {
      // static String lastCode = "";
      if (btInput != lastBTCode) {
        char code[5];
        btInput.toCharArray(code, 5);
        addItem(code);
        lastBTCode = btInput;
      }
    } else {
      Serial.print("Invalid code received: ");
      Serial.println(btInput);
    }
  }
}

void checkRFID() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  char uid[9] = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    sprintf(&uid[i * 2], "%02X", rfid.uid.uidByte[i]);
  }

  if (strcmp(uid, unlockCard) == 0) {
    authenticated = true;
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("Cart Unlocked!");
    lcd.setCursor(0, 1); lcd.print("Enter item code");
    playRFIDSuccessMelody();
    delay(2000);
    return;
  }

  lcd.clear();
  playErrorTone();
  lcd.setCursor(0, 0); lcd.print("Access Denied!");
  tone(BUZZER_PIN, 400, 300);
  delay(2000);
  lcd.setCursor(0, 0); lcd.print("Scan Card to Start");
}

void handleKey(char key) {
  playButtonBeep();
  if (key == '*') {
    static unsigned long lastStarPress = 0;
    unsigned long now = millis();

    if (now - lastStarPress < 1000) {   // pressed twice within 1s
      resetSystem();  // full system reset
      lcd.clear();
      lcd.setCursor(0, 0); lcd.print("System Reset!");
      delay(1500);
    } else {
      inputPos = 0;
      memset(input, 0, sizeof(input));
      lcd.setCursor(0, 2); lcd.print("Cleared     ");
    }

    lastStarPress = now;
  } else if (key == '#') {
    if (inputPos == 4) {
      addItem(input);
      inputPos = 0;
      memset(input, 0, sizeof(input));
    }
  } else if (key >= '0' && key <= '9') {
    if (inputPos < 4) {
      input[inputPos++] = key;
      lcd.setCursor(0, 2);
      lcd.print("Code: "); lcd.print(input);
    }
  } else if (key == 'A') {
    showTotal();
  } else if (key == 'B') {
    checkout();
  } else if (key == 'C') {
    if (inputPos == 4) {
      removeItem(input);
      inputPos = 0;
      memset(input, 0, sizeof(input));
    }
  } else if (key == 'D') {
    inputPos = 0;
    memset(input, 0, sizeof(input));
    lcd.setCursor(0, 2); lcd.print("Reset        ");
  }
}

void addItem(const char* code) {
  for (int i = 0; i < itemCountTotal; i++) {
    if (strcmp(code, items[i].code) == 0) {
      total += items[i].price;
      itemCount++;
      cartQty[i]++;// increase qty of this item

      lcd.clear();
      lcd.setCursor(0, 0); lcd.print("Added:");
      lcd.print(items[i].name);
      lcd.setCursor(0, 1); lcd.print("Price:$");
      lcd.print(items[i].price, 2);
      lcd.setCursor(0, 2); lcd.print("Total:$");
      lcd.print(total, 2);

      openCart();
      tone(BUZZER_PIN, 1200, 100);
      delay(2000);

         // ➡ New waiting message
lcd.clear();
lcd.setCursor(0, 0); lcd.print("I am waiting...");
lcd.setCursor(0, 1); lcd.print("for your next item");
delay(1500);  // show message 1.5s (you can adjust)

      return;
    }
  }
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Item Not Found");
  playErrorTone();
  tone(BUZZER_PIN, 300, 500);
  delay(1500);
}

void removeItem(const char* code) {
  for (int i = 0; i < itemCountTotal; i++) {
    if (strcmp(code, items[i].code) == 0) {
      if (cartQty[i] > 0) {   // only remove if exists
        cartQty[i]--;
        total -= items[i].price;
        itemCount--;

        lcd.clear();
        lcd.setCursor(0, 0); lcd.print("Removed:");
        lcd.print(items[i].name);
        lcd.setCursor(0, 1); lcd.print("Price:$");
        lcd.print(items[i].price, 2);
        lcd.setCursor(0, 2); lcd.print("Total:$");
        lcd.print(total, 2);
        tone(BUZZER_PIN, 800, 100);
        openCart();
        
        delay(2000);
      } else {
        lcd.clear();
        lcd.setCursor(0, 0); lcd.print("Not in cart!");
        playErrorTone();
        delay(1500);
      }
      return;
    }
  }
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Item Not Found");
  playErrorTone();
  delay(1500);
}

void openCart(int baseTime = 5000, int extendTime = 10000) {
  if (!cartOpen) {
    cartDoor.write(90);   // open
    cartOpen = true;

    unsigned long openStart = millis();
    while (millis() - openStart < baseTime) {
      char key = keypad.getKey();
      if (key == 'C') {
        openStart = millis();  // reset timer
        baseTime = extendTime; // extend period
        lcd.setCursor(0, 2);
        lcd.print("Extra Time Added ");
      }
    }

    // Close cart door
    cartDoor.write(0);
    delay(500);   // small settle delay
    cartOpen = false;
  }
}


void showTotal() {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Items: ");
  lcd.print(itemCount);
  lcd.setCursor(0, 1); lcd.print("Total: $");
  lcd.print(total, 2);
  delay(2000);
}

void checkout() {
  if (itemCount == 0) {
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("Cart is empty!");
    delay(1500);
    return;
  }

  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Scan to pay...");
  unsigned long start = millis();
  while (millis() - start < 10000) {
    if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
      char uid[9] = "";
      for (byte i = 0; i < rfid.uid.size; i++) {
        sprintf(&uid[i * 2], "%02X", rfid.uid.uidByte[i]);
      }

      if (strcmp(uid, paymentCard) == 0) {
        // Correct payment card
        lcd.clear();
        playPaymentMelody();
        lcd.setCursor(0, 0); lcd.print("Payment OK!");
        lcd.setCursor(0, 1); lcd.print("Thank you!");
        tone(BUZZER_PIN, 1000, 100);
        delay(3000);
        
      openCart(10000, 10000);   // open 10s, extendable if 'C'

      resetSystem();
      return;

      } else {
        lcd.clear();
        playErrorTone();
        lcd.setCursor(0, 0); lcd.print("Invalid Card!");
        delay(6000);
      }
    }
  }
  
  lcd.clear();
  playErrorTone();
  lcd.setCursor(0, 0); lcd.print("Timeout!");
  delay(1500);
}

void resetSystem() {
  // --- stop any ongoing signals / motion ---
  noTone(BUZZER_PIN);
  digitalWrite(VIBRATOR_PIN, LOW);

  // close door & clear flag
  cartDoor.write(0);
  cartOpen = false;

  // --- flush inputs / buffers ---
  while (bt.available()) bt.read();
  while (Serial.available()) Serial.read();
  // drain any stuck keypad events (Keypad_I2C has no clear; just read a few times)
  for (uint8_t i = 0; i < 10; i++) { keypad.getKey(); delay(5); }

  // --- fully re-init RFID (important after payments) ---
  rfid.PCD_StopCrypto1();
  rfid.PICC_HaltA();
  rfid.PCD_Reset();
  rfid.PCD_Init();

  // --- optional: refresh keypad driver over I2C ---
  keypad.begin();

  // --- clear app state ---
  authenticated = false;
  itemCount = 0;
  total = 0.0;
  memset(input, 0, sizeof(input));
  inputPos = 0;
  for (int i = 0; i < itemCountTotal; i++) cartQty[i] = 0;
  lastBTCode = "";

  // --- UI ---
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Restarting...");
  delay(600);
  lcd.clear();
  lcd.setCursor(3, 0); lcd.print(">> SMART CART <<");
  lcd.setCursor(1, 1); lcd.print("Welcome to ShopX");
  lcd.setCursor(0, 3); lcd.print("Scan Card to Start");
}


void checkObstacle() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH);
  float dist = duration * 0.034 / 2;

  if (dist > 0 && dist < 20) {
    digitalWrite(VIBRATOR_PIN, HIGH);
    delay(100);
    digitalWrite(VIBRATOR_PIN, LOW);
  }
}