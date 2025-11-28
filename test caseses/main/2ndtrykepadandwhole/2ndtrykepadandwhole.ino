#include <SoftwareSerial.h>
#include <Keypad.h>

// Keypad layout
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

// Wiring
byte rowPins[ROWS] = {5, 6, 7, 8};    
byte colPins[COLS] = {9, 10, 11, 12};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);
String keypadInput = "";

// Bluetooth
SoftwareSerial bluetooth(2, 3); // RX, TX
#define BUZZER_PIN 4

// Product structure
struct Product {
  String code;
  String name;
  float price;
};

// Inventory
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

// Cart
struct CartItem {
  String code;
  String name;
  float price;
  int qty;
};

CartItem cart[20];
int cartCount = 0;

String input = "";
bool ready = false;

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
  Serial.begin(9600);
  bluetooth.begin(9600);

  Serial.println("✅ Arduino Ready. Connect via Bluetooth and send product code or command.");
  bluetooth.println("✅ Bluetooth Connected to Arduino.");
  Serial.println("✅ Keypad Test Successfully...");
  bluetooth.println("Type product number (1-10) or:");
  bluetooth.println("A=MENU, B=CART, C=TOTAL, D=CHECKOUT, *=CLEAR");

  showMenu();
}

void loop() {
  handleBluetooth();
  handleKeypad();
  handleSerialEcho();
}

// ================== Serial to Bluetooth Echo ==================
void handleSerialEcho() {
  if (Serial.available()) {
    char pcData = Serial.read();
    bluetooth.write(pcData);
  }
}

// ================== Keypad ==================
void handleKeypad() {
  char key = keypad.getKey();
  if (key) {
    if (key >= '0' && key <= '9') {
      keypadInput += key;
      bluetooth.print(key);
    } 
    else if (key == '#') {
      if (keypadInput.length() > 0) {
        Serial.println("📲 Entered: " + keypadInput);
        cmd(keypadInput);
        keypadInput = "";
      }
    } 
    else if (key == 'A') {
      cmd("MENU");
    } 
    else if (key == 'B') {
      cmd("CART");
    } 
    else if (key == 'C') {
      cmd("TOTAL");
    } 
    else if (key == 'D') {
      cmd("CHECKOUT");
    } 
    else if (key == '*') {
      cmd("CLEAR");
      keypadInput = "";
    }
  }
}

// ================== Bluetooth ==================
void handleBluetooth() {
  if (bluetooth.available()) {
    char c = bluetooth.read();
    Serial.write(c);
    if (c == '\n' || c == '\r') ready = true;
    else input += c;
  }

  if (ready) {
    input.trim();
    input.replace("\r", "");
    input.replace("\n", "");
    input.toUpperCase();

    if (input.length() == 0) {
      input = "";
      ready = false;
      return;
    }

    Serial.println("\n📥 Received (raw): '" + input + "'");
    cmd(input);
    input = "";
    ready = false;
  }
}

// ================== Beep ==================
void beep(int times) {
  for (int i = 0; i < times; i++) {
    tone(BUZZER_PIN, 1000);
    delay(100);
    noTone(BUZZER_PIN);
    delay(100);
  }
}

// ================== Command Handler ==================
void cmd(String cmd) {
  cmd.trim(); // Clean spaces
  Serial.println("🧾 Handling command: " + cmd);
  if (cmd == "MENU") showMenu();
  else if (cmd == "CART") showCart();
  else if (cmd == "TOTAL") showTotal();
  else if (cmd == "CLEAR") clearCart();
  else if (cmd == "CHECKOUT") checkout();
  else addToCart(cmd);
}

// ================== Menu ==================
void showMenu() {
  bluetooth.println("📋 === MENU ===");
  for (int i = 0; i < 10; i++) {
    bluetooth.println(inventory[i].code + ": " + inventory[i].name + " $" + String(inventory[i].price, 2));
  }
}

// ================== Add to Cart ==================
void addToCart(String code) {
  code.trim();
  Serial.println("🔍 Checking code: '" + code + "'");

  for (int i = 0; i < 10; i++) {
    if (inventory[i].code.equals(code)) {
      for (int j = 0; j < cartCount; j++) {
        if (cart[j].code == code) {
          cart[j].qty++;
          bluetooth.println("🛒 Updated: " + cart[j].name + " x" + cart[j].qty);
          return;
        }
      }
      if (cartCount < 20) {
        cart[cartCount++] = {code, inventory[i].name, inventory[i].price, 1};
        bluetooth.println("✅ Added: " + inventory[i].name);
        beep(1);
      }
      return;
    }
  }
  bluetooth.println("❌ Item not found");
}

// ================== Show Cart ==================
void showCart() {
  bluetooth.println("🛒 === CART ===");
  if (cartCount == 0) {
    bluetooth.println("Cart is empty");
    return;
  }
  for (int i = 0; i < cartCount; i++) {
    bluetooth.println(cart[i].code + ": " + cart[i].name + " x" + cart[i].qty + " $" + String(cart[i].price, 2));
  }
}

// ================== Total ==================
void showTotal() {
  float total = 0;
  for (int i = 0; i < cartCount; i++) {
    total += cart[i].price * cart[i].qty;
  }
  bluetooth.println("💰 TOTAL: $" + String(total, 2));
}

// ================== Clear Cart ==================
void clearCart() {
  cartCount = 0;
  bluetooth.println("🧹 Cart cleared");
}

// ================== Checkout ==================
void checkout() {
  showCart();
  showTotal();
  bluetooth.println("🎉 Thank you!");
  beep(2);
  clearCart();
}
