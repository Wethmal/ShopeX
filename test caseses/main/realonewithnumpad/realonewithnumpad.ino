#include <SoftwareSerial.h>
#include <Keypad.h>

// ================== KEYPAD SETUP ==================
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

byte rowPins[ROWS] = {5, 6, 7, 8};
byte colPins[COLS] = {9, 10, 11, 12};
Keypad keypad1 = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);
String keypadInput = "";

// ================== BLUETOOTH SETUP ==================
SoftwareSerial bluetooth(2, 3); // RX, TX
#define BUZZER_PIN 4

// ================== PRODUCT SETUP ==================
struct Product {
  String code;
  String name;
  float price;
};

Product inventory[10] = {
  {"1", "iPhone 15", 999.99},
  {"2", "Galaxy S24", 899.99},
  {"3", "iPad Pro", 799.99},
  {"4", "MacBook Air", 1299.99},
  {"5", "AirPods", 249.99},
  {"6", "Samsung Watch", 399.99},
  {"7", "Dell Monitor", 299.99},
  {"8", "Mouse", 79.99},
  {"9", "Speaker", 149.99},
  {"10", "USB-C Cable", 29.99}
};

struct CartItem {
  String code;
  String name;
  float price;
  int qty;
};

CartItem cart[20];
int cartCount = 0;
String input = "";

// ================== SETUP ==================
void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
  Serial.begin(9600);
  bluetooth.begin(9600);

  Serial.println("Arduino Ready");
  bluetooth.println("Welcome to SmartCart!");
  bluetooth.println("Type product number (1-10) or:");
  bluetooth.println("A=MENU, B=CART, C=TOTAL, D=CHECKOUT, *=CLEAR");
  
  showMenu();
}

// ================== MAIN LOOP ==================
void loop() {
  handleBluetooth();
  handleKeypad();
  handleSerialEcho();
}

// ================== BLUETOOTH INPUT ==================
void handleBluetooth() {
  if (bluetooth.available()) {
    char c = bluetooth.read();
    if (c == '\n' || c == '\r') {
      if (input.length() > 0) {
        input.trim();
        processCommand(input);
        input = "";
      }
    } else {
      input += c;
    }
  }
}

// ================== KEYPAD INPUT ==================
void handleKeypad() {
  char key = keypad1.getKey();
  if (key) {
    if (key >= '0' && key <= '9') {
      keypadInput += key;
      bluetooth.print(key);
    } 
    else if (key == '#') {
      if (keypadInput.length() > 0) {
        processCommand(keypadInput);
        keypadInput = "";
      }
    } 
    else if (key == 'A') {
      processCommand("MENU");
    } 
    else if (key == 'B') {
      processCommand("CART");
    } 
    else if (key == 'C') {
      processCommand("TOTAL");
    } 
    else if (key == 'D') {
      processCommand("CHECKOUT");
    } 
    else if (key == '*') {
      processCommand("CLEAR");
      keypadInput = "";
    }
  }
}

// ================== SERIAL TO BLUETOOTH ==================
void handleSerialEcho() {
  if (Serial.available()) {
    char pcData = Serial.read();
    bluetooth.write(pcData);
  }
}

// ================== BEEP SOUND ==================
void beep(int times) {
  for (int i = 0; i < times; i++) {
    tone(BUZZER_PIN, 1000, 100);
    delay(200);
  }
}

// ================== PROCESS COMMANDS ==================
void processCommand(String cmd) {
  cmd.trim();
  
  if (cmd == "MENU") {
    showMenu();
  }
  else if (cmd == "CART") {
    showCart();
  }
  else if (cmd == "TOTAL") {
    showTotal();
  }
  else if (cmd == "CLEAR") {
    clearCart();
  }
  else if (cmd == "CHECKOUT") {
    checkout();
  }
  else {
    addToCart(cmd);
  }
}

// ================== SHOW MENU ==================
void showMenu() {
  bluetooth.println("\n=== MENU ===");
  for (int i = 0; i < 10; i++) {
    bluetooth.println(inventory[i].code + ": " + inventory[i].name + " - $" + String(inventory[i].price, 2));
  }
  bluetooth.println("============");
}

// ================== SHOW CART ==================
void showCart() {
  bluetooth.println("\n=== CART ===");
  if (cartCount == 0) {
    bluetooth.println("Cart is empty");
    return;
  }
  for (int i = 0; i < cartCount; i++) {
    bluetooth.println(cart[i].code + ": " + cart[i].name + " x" + cart[i].qty + " - $" + String(cart[i].price * cart[i].qty, 2));
  }
  bluetooth.println("============");
}

// ================== SHOW TOTAL ==================
void showTotal() {
  float total = 0;
  for (int i = 0; i < cartCount; i++) {
    total += cart[i].price * cart[i].qty;
  }
  bluetooth.println("\nTOTAL: $" + String(total, 2));
}

// ================== CLEAR CART ==================
void clearCart() {
  cartCount = 0;
  bluetooth.println("Cart cleared!");
}

// ================== CHECKOUT ==================
void checkout() {
  bluetooth.println("\n=== CHECKOUT ===");
  showCart();
  showTotal();
  bluetooth.println("Thank you for shopping!");
  clearCart();
  beep(2);
}

// ================== ADD TO CART ==================
void addToCart(String code) {
  // Find product in inventory
  for (int i = 0; i < 10; i++) {
    if (inventory[i].code == code) {
      // Check if item already in cart
      for (int j = 0; j < cartCount; j++) {
        if (cart[j].code == code) {
          cart[j].qty++;
          bluetooth.println("Updated: " + cart[j].name + " x" + cart[j].qty);
          beep(1);
          return;
        }
      }
      
      // Add new item to cart
      if (cartCount < 20) {
        cart[cartCount] = {code, inventory[i].name, inventory[i].price, 1};
        cartCount++;
        bluetooth.println("Added: " + inventory[i].name);
        beep(1);
      } else {
        bluetooth.println("Cart is full!");
      }
      return;
    }
  }
  
  bluetooth.println("Item not found! Use numbers 1-10");
}