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
MFRC522 mfrc522(SS_PIN, RST_PIN);  
Servo cartDoor;

// Function declarations
void playStartupMelody();
void playRFIDSuccessMelody();
void playPaymentMelody();
void playErrorTone();
void playButtonBeep();
void displayGreeting();
void handleKey(char key);
void addItem(const char* code);
void removeItem(const char* code);
void openCart(int baseTime = 5000, int extendTime = 10000);
void showTotal();
void checkout();
void resetSystem();
void checkObstacle();
void unlockCart();

// Flags and counters
bool authenticated = false;
bool cartOpen = false;
int itemCount = 0;
float total = 0.0;
char input[5] = "";
byte inputPos = 0; //Tracks current position in input[]
String lastBTCode = "";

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
  {"1002", "Biscuit", 100.45},
  {"1003", "Sugar 1Kg", 500.20},
  {"1004", "Cocacola 250ml", 120.10},
  {"1005", "Chocolate", 70.00}
};

const int itemCountTotal = sizeof(items) / sizeof(items[0]);

// RFID card UIDs 
String rfidUnlockTag = "41355A1A";    
String rfidPaymentTag = "220A3A03";   

// Barcode codes
String unlockCode = "6767";   
String paymentCode = "9999"; 

int cartQty[itemCountTotal];  // array to store quantities of each item

// Audio functions
void playStartupMelody() {
  tone(BUZZER_PIN, 880, 100);   // A5
  delay(120);
  tone(BUZZER_PIN, 988, 100);   // B5
  delay(120);
  tone(BUZZER_PIN, 1046, 150);  // C6
  delay(200);
  noTone(BUZZER_PIN);
}

void playRFIDSuccessMelody() {
  tone(BUZZER_PIN, 1318, 120);  // E6
  delay(150);
  tone(BUZZER_PIN, 1567, 120);  // G6
  delay(200);
  noTone(BUZZER_PIN);
}

void playPaymentMelody() {
  tone(BUZZER_PIN, 1046, 100);  // C6
  delay(120);
  tone(BUZZER_PIN, 1318, 150);  // E6
  delay(150);
  tone(BUZZER_PIN, 1760, 200);  // A6
  delay(250);
  noTone(BUZZER_PIN);
}

void playErrorTone() {
  tone(BUZZER_PIN, 330, 300);   // E4
  delay(100);
  tone(BUZZER_PIN, 262, 300);   // C4
  delay(400);
  noTone(BUZZER_PIN);
}

void playButtonBeep() {
  tone(BUZZER_PIN, 1000, 30);
  delay(50);
  noTone(BUZZER_PIN);
}

void setup() {
  playStartupMelody();
  Wire.begin();//Starts I²C communication
  keypad.begin();
  Serial.begin(9600);
  bt.begin(9600);
  lcd.init(); 
  lcd.backlight();
  SPI.begin(); 
  mfrc522.PCD_Init();  // Initializes the RFID reader module.
  cartDoor.attach(SERVO_PIN); //Attaches servo moto
  cartDoor.write(0);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(VIBRATOR_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // Initialize cart quantities to zero
  for (int i = 0; i < itemCountTotal; i++) {
    cartQty[i] = 0;
  }

  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(">>Welcome TO ShopX<<");
  lcd.setCursor(0, 2); lcd.print("SCAN YOUR TAG OR BID");
  lcd.setCursor(2, 3); lcd.print(">>TO UNLOCK<<");
}

void displayGreeting() {
  lcd.setCursor(0, 0); lcd.print(">>Welcome TO ShopX<<");
  lcd.setCursor(2, 1); lcd.print("----------------");
  lcd.setCursor(0, 2); lcd.print("SCAN YOUR TAG OR BID");
  lcd.setCursor(3, 3); lcd.print(">>TO UNLOCK<<");

}

void loop() {
  checkObstacle();
  btin();
  rfidin();
  authkey();

}

void btin(){

  // If not authenticated, show greeting message
  if (!authenticated) {
    displayGreeting();
  }

  // Bluetooth handling
  if (bt.available()) {
    String btInput = bt.readStringUntil('\n'); 
    btInput.trim();

    // Unlock via barcode
    if (btInput == unlockCode && !authenticated) {
      unlockCart();
    }
    // Payment via barcode
    else if (btInput == paymentCode && authenticated) {
      checkout();
    }
    // Item codes (only if unlocked)
  else if (btInput.length() == 4 && authenticated) {
  char code[5];
  btInput.toCharArray(code, 5);//Converts Bluetooth input (String) into a char array (code) with max length 5.
  addItem(code);
}

  }

}

void rfidin(){

  // RFID handling              //sees if a new RFID tag is detected.   //reads the unique ID (UID) of that tag.
  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    String cardID = "";  //Creates cardID string from the UID bytes.
    for (byte i = 0; i < mfrc522.uid.size; i++) {
      cardID += String(mfrc522.uid.uidByte[i] < 0x10 ? "0" : ""); //adds leading zero if byte < 16 (for formatting).
      cardID += String(mfrc522.uid.uidByte[i], HEX); //Converts each UID byte into hexadecimal and adds to cardID.
    }
    cardID.toUpperCase();

    // Unlock via RFID card
    if (cardID == rfidUnlockTag && !authenticated) {
      unlockCart();
    }
    // Payment via RFID card
    else if (cardID == rfidPaymentTag && authenticated) {
      checkout();
    }

    mfrc522.PICC_HaltA(); //Converts ID to uppercase letters (e.g., a3f2 → A3F2).  Helps avoid mismatch (case-sensitive errors).
    mfrc522.PCD_StopCrypto1();
  }

  
}

void authkey(){

  // Handle keypad only if authenticated
  if (authenticated) {
    char key = keypad.getKey();
    if (key) handleKey(key);
  }

}

void unlockCart() {
  authenticated = true;
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Cart Unlocked!");
  lcd.setCursor(0, 1); lcd.print("Enter item code");
  playRFIDSuccessMelody();
  delay(2000);
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Ready to shop!");
  lcd.setCursor(0, 1); lcd.print("Scan items or");
  lcd.setCursor(0, 2); lcd.print("Enter code + #");
}

void handleKey(char key) {
  playButtonBeep();
  
  if (key == '*') {
    static unsigned long lastStarPress = 0; //Used to detect double-press or control timing.
    unsigned long now = millis();

    if (now - lastStarPress < 1000) {   // pressed twice within 1s
      resetSystem();
      lcd.clear();
      lcd.setCursor(0, 0); lcd.print("System Reset!");
      delay(1500);
      return;
    } else {
      // Clear current input
      inputPos = 0;
      memset(input, 0, sizeof(input)); //fill a block of memory with a specific value.
      lcd.setCursor(0, 2); lcd.print("Cleared         ");
    }
    lastStarPress = now;
  } 
  else if (key == '#') {
    if (inputPos == 4) {
      addItem(input);
      inputPos = 0;
      memset(input, 0, sizeof(input));
    }
  } 
  else if (key >= '0' && key <= '9') {
    if (inputPos < 4) {
      input[inputPos++] = key;
      lcd.setCursor(0, 2);
      lcd.print("Code: "); 
      lcd.print(input);
      // Clear remaining characters  (strlen  =  function that calculates the length of a string)
      for (int i = strlen(input); i < 4; i++) { 
        lcd.print(" ");
      }
    }
  } 
  else if (key == 'A') {
    showTotal();
  } 
  else if (key == 'B') {
    checkout();
  } 
  else if (key == 'C') {
    if (inputPos == 4) {
      removeItem(input);
      inputPos = 0;
      memset(input, 0, sizeof(input));
    }
  } 
  else if (key == 'D') {
    inputPos = 0;
    memset(input, 0, sizeof(input));
    lcd.setCursor(0, 2); lcd.print("Input cleared    ");
  }
}

void addItem(const char* code) {
  for (int i = 0; i < itemCountTotal; i++) {
    if (strcmp(code, items[i].code) == 0) {
      total += items[i].price;
      itemCount++;
      cartQty[i]++;

      lcd.clear();
      lcd.setCursor(0, 0); lcd.print("Added:");
      lcd.setCursor(0, 1); lcd.print(items[i].name);
      lcd.setCursor(0, 2); lcd.print("Price: $");
      lcd.print(items[i].price, 2);
      lcd.setCursor(0, 3); lcd.print("Total: $");
      lcd.print(total, 2);

      openCart();
      tone(BUZZER_PIN, 1200, 100);
      delay(2000);
      noTone(BUZZER_PIN);

      // Waiting message
      lcd.clear();
      lcd.setCursor(0, 0); lcd.print("I am waiting...");
      lcd.setCursor(0, 1); lcd.print("for your next item");
      delay(1500);
      return;
    }
  }
  
  // Item not found
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Item Not Found");
  lcd.setCursor(0, 1); lcd.print("Code: ");
  lcd.print(code);
  playErrorTone();
  delay(1500);
}

void removeItem(const char* code) {
  for (int i = 0; i < itemCountTotal; i++) {
    if (strcmp(code, items[i].code) == 0) {    //strcmp function used to compare two C-style strings
      if (cartQty[i] > 0) {
        cartQty[i]--;
        total -= items[i].price;
        itemCount--;

        lcd.clear();
        lcd.setCursor(0, 0); lcd.print("Removed:");
        lcd.setCursor(0, 1); lcd.print(items[i].name);
        lcd.setCursor(0, 2); lcd.print("Price: $");
        lcd.print(items[i].price, 2);
        lcd.setCursor(0, 3); lcd.print("Total: $");
        lcd.print(total, 2);
        
        tone(BUZZER_PIN, 800, 100);
        delay(150);
        noTone(BUZZER_PIN);
        openCart();
        delay(2000);
      } else {
        lcd.clear();
        lcd.setCursor(0, 0); lcd.print("Not in cart!");
        lcd.setCursor(0, 1); lcd.print(items[i].name);
        playErrorTone();
        delay(1500);
      }
      return;
    }
  }
  
  // Item not found
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Item Not Found");
  lcd.setCursor(0, 1); lcd.print("Code: ");
  lcd.print(code);
  playErrorTone();
  delay(1500);
}

void openCart(int baseTime, int extendTime) {
  if (!cartOpen) {
    cartDoor.write(130);
    cartOpen = true;

    unsigned long openStart = millis();
    bool timeExtended = false;
    
    while (millis() - openStart < baseTime) {
      char key = keypad.getKey();
      if (key == 'C' && !timeExtended) {
        openStart = millis();
        baseTime = extendTime;
        timeExtended = true;
        lcd.setCursor(0, 3);
        lcd.print("Time Extended!   ");
        delay(500);
      }
    }

    cartDoor.write(0);
    delay(500);
    cartOpen = false;
  }
}

void showTotal() {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Shopping Summary:");
  lcd.setCursor(0, 1); lcd.print("Items: ");
  lcd.print(itemCount);
  lcd.setCursor(0, 2); lcd.print("Total: $");
  lcd.print(total, 2);
  lcd.setCursor(0, 3); lcd.print("Press B to pay");
  delay(3000);
}

void checkout() {
  if (itemCount == 0) {
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("Cart is empty!");
    lcd.setCursor(0, 1); lcd.print("Add items first");
    delay(1500);
    return;
  }

  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Total: $");
  lcd.print(total, 2);
  lcd.setCursor(0, 1); lcd.print("Scan payment card");
  lcd.setCursor(0, 2); lcd.print("or use barcode");
  
  unsigned long start = millis();
  while (millis() - start < 15000) { // 15 second timeout
    // Check for payment via Bluetooth barcode
    if (bt.available()) {
      String btInput = bt.readStringUntil('\n');
      btInput.trim();
      if (btInput == paymentCode) {
        processPayment();
        return;
      }
    }
    
    // Check for payment via RFID
    if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
      String cardID = "";
      for (byte i = 0; i < mfrc522.uid.size; i++) {
        cardID += String(mfrc522.uid.uidByte[i] < 0x10 ? "0" : "");
        cardID += String(mfrc522.uid.uidByte[i], HEX);
      }
      cardID.toUpperCase();

      if (cardID == rfidPaymentTag) {
        mfrc522.PICC_HaltA();
        mfrc522.PCD_StopCrypto1();
        processPayment();
        return;
      } else {
        lcd.clear();
        lcd.setCursor(0, 0); lcd.print("Invalid Card!");
        lcd.setCursor(0, 1); lcd.print("Try again...");
        playErrorTone();
        delay(2000);
        lcd.clear();
        lcd.setCursor(0, 0); lcd.print("Total: $");
        lcd.print(total, 2);
        lcd.setCursor(0, 1); lcd.print("Scan payment card");
      }
      mfrc522.PICC_HaltA();
      mfrc522.PCD_StopCrypto1();
    }
  }
  
  // Timeout
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Payment Timeout!");
  lcd.setCursor(0, 1); lcd.print("Try again later");
  playErrorTone();
  delay(2000);
}

void processPayment() {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Processing...");
  playPaymentMelody();
  delay(1000);
  
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Payment Success!");
  lcd.setCursor(0, 1); lcd.print("Thank you!");
  lcd.setCursor(0, 2); lcd.print("Paid: $");
  lcd.print(total, 2);
  
  tone(BUZZER_PIN, 1500, 200);
  delay(300);
  tone(BUZZER_PIN, 1800, 200);
  delay(3000);
  noTone(BUZZER_PIN);
  
  openCart(10000, 15000); // Open for 10s, extendable to 15s
  resetSystem();
}

void resetSystem() {
  // Stop any ongoing signals
  noTone(BUZZER_PIN);
  digitalWrite(VIBRATOR_PIN, LOW);

  // Close door
  cartDoor.write(0);
  cartOpen = false;

  // Clear buffers
  while (bt.available()) bt.read();
  while (Serial.available()) Serial.read();
  
  // Clear keypad buffer
  for (uint8_t i = 0; i < 10; i++) { 
    keypad.getKey(); 
    delay(5); 
  }

  // Reset RFID
  mfrc522.PCD_StopCrypto1();
  mfrc522.PICC_HaltA();
  mfrc522.PCD_Reset();
  delay(100);
  mfrc522.PCD_Init();

  // Reinitialize keypad
  keypad.begin();

  // Clear application state
  authenticated = false;
  itemCount = 0;
  total = 0.0;
  memset(input, 0, sizeof(input));
  inputPos = 0;
  for (int i = 0; i < itemCountTotal; i++) cartQty[i] = 0;
  lastBTCode = "";

  // Reset display
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("Restarting...");
  delay(1000);
  lcd.clear();
  lcd.setCursor(3, 0); lcd.print(">>SMART CART<<");
  lcd.setCursor(3, 1); lcd.print("Welcome TO ShopX!");
  lcd.setCursor(3, 3); lcd.print(">>Scan Your Key<<");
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