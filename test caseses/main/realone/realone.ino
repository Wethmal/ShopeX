#include <SoftwareSerial.h>

// HC-05 Bluetooth module on pins 2 (RX), 3 (TX)
SoftwareSerial bluetooth(2, 3); // RX, TX
#define BUZZER_PIN 4


// Product structure
struct Product {
  String code;
  String name;
  float price;
};

// Inventory list
Product inventory[10] = {
  {"001", "iPhone 15", 999.99},
  {"002", "Galaxy S24", 899.99},
  {"003", "iPad Pro", 799.99},
  {"004", "MacBook Air", 1299.99},
  {"005", "AirPods", 249.99},
  {"006", "Samsung Watch", 399.99},
  {"007", "Dell Monitor", 299.99},
  {"008", "Mouse", 79.99},
  {"009", "Speaker", 149.99},
  {"010", "USB-C Cable", 29.99}
};

// Cart structure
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
  showMenu();
}

void loop() {
  // Receive from Bluetooth
  if (bluetooth.available()) {
    char c = bluetooth.read();
    Serial.write(c); // Echo to Serial Monitor
    if (c == '\n' || c == '\r') ready = true;
    else input += c;
  }

  // Process input
  if (ready) {
    input.trim();
    input.replace("\r", "");
    input.replace("\n", "");
    input.toUpperCase();

    // ✅ Skip empty lines
    if (input.length() == 0) {
      input = "";
      ready = false;
      return;
    }

    Serial.println("\n📥 Received (raw): '" + input + "'");
    process(input);
    input = "";
    ready = false;
  }

  // Optional: echo Serial input to Bluetooth
  if (Serial.available()) {
    char pcData = Serial.read();
    bluetooth.write(pcData);
  }
}

void beep(int times) {
  for (int i = 0; i < times; i++) {
    tone(BUZZER_PIN, 1000);  // 1kHz tone
    delay(100);              // 100 ms beep
    noTone(BUZZER_PIN);
    delay(100);              // Pause between beeps
  }
}


// Handle commands and product codes
void process(String cmd) {
  if (cmd == "MENU") showMenu();
  else if (cmd == "CART") showCart();
  else if (cmd == "TOTAL") showTotal();
  else if (cmd == "CLEAR") clearCart();
  else if (cmd == "CHECKOUT") checkout();
  else addToCart(cmd);
}

// Display product list
void showMenu() {
  bluetooth.println("📋 === MENU ===");
  for (int i = 0; i < 10; i++) {
    bluetooth.println(inventory[i].code + ": " + inventory[i].name + " $" + String(inventory[i].price, 2));
  }
}

// Add item to cart
void addToCart(String code) {
  Serial.println("🔍 Checking code: '" + code + "'");
  for (int i = 0; i < 10; i++) {
    if (inventory[i].code.equals(code)) {
      // If already in cart
      for (int j = 0; j < cartCount; j++) {
        if (cart[j].code == code) {
          cart[j].qty++;
          bluetooth.println("🛒 Updated: " + cart[j].name + " x" + cart[j].qty);
          return;
        }
      }
      // Add new item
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

// Show cart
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

// Show total cost
void showTotal() {
  float total = 0;
  for (int i = 0; i < cartCount; i++) {
    total += cart[i].price * cart[i].qty;
  }
  bluetooth.println("💰 TOTAL: $" + String(total, 2));
}

// Clear cart
void clearCart() {
  cartCount = 0;
  bluetooth.println("🧹 Cart cleared");
}

// Checkout
void checkout() {
  showCart();
  showTotal();
  bluetooth.println("🎉 Thank you!");
  beep(2);

  clearCart();
}