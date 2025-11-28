#include <SoftwareSerial.h>

// HC-05 Bluetooth module connections
SoftwareSerial bluetooth(2, 3); // RX, TX pins for HC-05

// Product structure
struct Product {
  String code;
  String name;
  float price;
};

// Product inventory (10 items)
Product inventory[10] = {
  {"001", "Apple iPhone 15", 999.99},
  {"002", "Samsung Galaxy S24", 899.99},
  {"003", "iPad Pro 11", 799.99},
  {"004", "MacBook Air", 1299.99},
  {"005", "AirPods Pro", 249.99},
  {"006", "Samsung Watch", 399.99},
  {"007", "Dell Monitor", 299.99},
  {"008", "Wireless Mouse", 79.99},
  {"009", "Bluetooth Speaker", 149.99},
  {"010", "USB-C Cable", 29.99}
};

// Shopping cart
struct CartItem {
  String code;
  String name;
  float price;
  int quantity;
};

CartItem cart[20]; // Maximum 20 items in cart
int cartCount = 0;
float totalAmount = 0.0;

String receivedData = "";
bool dataComplete = false;

void setup() {
  Serial.begin(9600);
  bluetooth.begin(9600);
  
  Serial.println("=== ARDUINO INVENTORY SYSTEM ===");
  Serial.println("Ready to receive item codes via Bluetooth");
  Serial.println("Available commands:");
  Serial.println("- Item code (001-010): Add to cart");
  Serial.println("- MENU: Show all products");
  Serial.println("- CART: Show current cart");
  Serial.println("- TOTAL: Calculate total");
  Serial.println("- CLEAR: Clear cart");
  Serial.println("- CHECKOUT: Finalize purchase");
  Serial.println("====================================");
  
  showMenu();
}

void loop() {
  // Check for Bluetooth data
  if (bluetooth.available()) {
    char inChar = bluetooth.read();
    
    if (inChar == '\n' || inChar == '\r') {
      dataComplete = true;
    } else {
      receivedData += inChar;
    }
  }
  
  // Process complete command
  if (dataComplete) {
    receivedData.trim();
    
    if (receivedData.length() > 0) {
      processCommand(receivedData);
    }
    
    // Reset for next command
    receivedData = "";
    dataComplete = false;
  }
}

void processCommand(String command) {
  command.toUpperCase();
  
  Serial.println("Received: " + command);
  bluetooth.println("Received: " + command);
  
  if (command == "MENU") {
    showMenu();
  } else if (command == "CART") {
    showCart();
  } else if (command == "TOTAL") {
    calculateTotal();
  } else if (command == "CLEAR") {
    clearCart();
  } else if (command == "CHECKOUT") {
    checkout();
  } else if (command.startsWith("REMOVE")) {
    // Format: REMOVE 001
    String itemCode = command.substring(7);
    removeFromCart(itemCode);
  } else {
    // Try to add item to cart
    addToCart(command);
  }
}

void showMenu() {
  Serial.println("\n=== PRODUCT MENU ===");
  bluetooth.println("\n=== PRODUCT MENU ===");
  
  for (int i = 0; i < 10; i++) {
    String line = inventory[i].code + " - " + inventory[i].name + " - $" + String(inventory[i].price, 2);
    Serial.println(line);
    bluetooth.println(line);
  }
  
  Serial.println("====================");
  bluetooth.println("====================");
}

void addToCart(String itemCode) {
  // Find product in inventory
  int productIndex = -1;
  for (int i = 0; i < 10; i++) {
    if (inventory[i].code == itemCode) {
      productIndex = i;
      break;
    }
  }
  
  if (productIndex == -1) {
    String error = "ERROR: Item code '" + itemCode + "' not found!";
    Serial.println(error);
    bluetooth.println(error);
    return;
  }
  
  // Check if item already in cart
  for (int i = 0; i < cartCount; i++) {
    if (cart[i].code == itemCode) {
      cart[i].quantity++;
      String msg = "Updated: " + cart[i].name + " (Qty: " + String(cart[i].quantity) + ")";
      Serial.println(msg);
      bluetooth.println(msg);
      return;
    }
  }
  
  // Add new item to cart
  if (cartCount < 20) {
    cart[cartCount].code = inventory[productIndex].code;
    cart[cartCount].name = inventory[productIndex].name;
    cart[cartCount].price = inventory[productIndex].price;
    cart[cartCount].quantity = 1;
    cartCount++;
    
    String msg = "Added: " + inventory[productIndex].name + " - $" + String(inventory[productIndex].price, 2);
    Serial.println(msg);
    bluetooth.println(msg);
  } else {
    String error = "ERROR: Cart is full!";
    Serial.println(error);
    bluetooth.println(error);
  }
}

void removeFromCart(String itemCode) {
  for (int i = 0; i < cartCount; i++) {
    if (cart[i].code == itemCode) {
      String msg = "Removed: " + cart[i].name;
      Serial.println(msg);
      bluetooth.println(msg);
      
      // Shift remaining items
      for (int j = i; j < cartCount - 1; j++) {
        cart[j] = cart[j + 1];
      }
      cartCount--;
      return;
    }
  }
  
  String error = "ERROR: Item '" + itemCode + "' not in cart!";
  Serial.println(error);
  bluetooth.println(error);
}

void showCart() {
  Serial.println("\n=== SHOPPING CART ===");
  bluetooth.println("\n=== SHOPPING CART ===");
  
  if (cartCount == 0) {
    Serial.println("Cart is empty");
    bluetooth.println("Cart is empty");
  } else {
    for (int i = 0; i < cartCount; i++) {
      float itemTotal = cart[i].price * cart[i].quantity;
      String line = cart[i].code + " - " + cart[i].name + 
                   " (Qty: " + String(cart[i].quantity) + 
                   ") - $" + String(cart[i].price, 2) + 
                   " each = $" + String(itemTotal, 2);
      Serial.println(line);
      bluetooth.println(line);
    }
  }
  
  Serial.println("=====================");
  bluetooth.println("=====================");
}

void calculateTotal() {
  totalAmount = 0.0;
  
  for (int i = 0; i < cartCount; i++) {
    totalAmount += cart[i].price * cart[i].quantity;
  }
  
  Serial.println("\n=== TOTAL CALCULATION ===");
  bluetooth.println("\n=== TOTAL CALCULATION ===");
  
  for (int i = 0; i < cartCount; i++) {
    float itemTotal = cart[i].price * cart[i].quantity;
    String line = cart[i].name + " x" + String(cart[i].quantity) + " = $" + String(itemTotal, 2);
    Serial.println(line);
    bluetooth.println(line);
  }
  
  Serial.println("------------------------");
  bluetooth.println("------------------------");
  Serial.println("TOTAL: $" + String(totalAmount, 2));
  bluetooth.println("TOTAL: $" + String(totalAmount, 2));
  Serial.println("========================");
  bluetooth.println("========================");
}

void clearCart() {
  cartCount = 0;
  totalAmount = 0.0;
  
  Serial.println("Cart cleared!");
  bluetooth.println("Cart cleared!");
}

void checkout() {
  if (cartCount == 0) {
    Serial.println("ERROR: Cart is empty!");
    bluetooth.println("ERROR: Cart is empty!");
    return;
  }
  
  calculateTotal();
  
  Serial.println("\n=== CHECKOUT RECEIPT ===");
  bluetooth.println("\n=== CHECKOUT RECEIPT ===");
  Serial.println("Date: " + getCurrentDate());
  bluetooth.println("Date: " + getCurrentDate());
  Serial.println("Items purchased: " + String(cartCount));
  bluetooth.println("Items purchased: " + String(cartCount));
  
  for (int i = 0; i < cartCount; i++) {
    float itemTotal = cart[i].price * cart[i].quantity;
    String line = cart[i].name + " x" + String(cart[i].quantity) + " = $" + String(itemTotal, 2);
    Serial.println(line);
    bluetooth.println(line);
  }
  
  Serial.println("------------------------");
  bluetooth.println("------------------------");
  Serial.println("FINAL TOTAL: $" + String(totalAmount, 2));
  bluetooth.println("FINAL TOTAL: $" + String(totalAmount, 2));
  Serial.println("Thank you for your purchase!");
  bluetooth.println("Thank you for your purchase!");
  Serial.println("========================");
  bluetooth.println("========================");
  
  // Clear cart after checkout
  clearCart();
}

String getCurrentDate() {
  // Simple date placeholder - you can add RTC module for real date
  return "2024-07-16";
}

void printHelp() {
  Serial.println("\n=== HELP ===");
  bluetooth.println("\n=== HELP ===");
  Serial.println("Commands:");
  bluetooth.println("Commands:");
  Serial.println("001-010: Add item to cart");
  bluetooth.println("001-010: Add item to cart");
  Serial.println("MENU: Show all products");
  bluetooth.println("MENU: Show all products");
  Serial.println("CART: Show current cart");
  bluetooth.println("CART: Show current cart");
  Serial.println("TOTAL: Calculate total");
  bluetooth.println("TOTAL: Calculate total");
  Serial.println("CLEAR: Clear cart");
  bluetooth.println("CLEAR: Clear cart");
  Serial.println("CHECKOUT: Finalize purchase");
  bluetooth.println("CHECKOUT: Finalize purchase");
  Serial.println("REMOVE XXX: Remove item from cart");
  bluetooth.println("REMOVE XXX: Remove item from cart");
  Serial.println("=============");
  bluetooth.println("=============");
}