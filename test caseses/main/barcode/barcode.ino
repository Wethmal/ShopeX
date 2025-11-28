#include <SoftwareSerial.h>
SoftwareSerial BTSerial(10, 11); // RX, TX

String barcode = "";

void setup() {
  Serial.begin(9600);      // For Serial Monitor
  BTSerial.begin(9600);    // For HC-05

  Serial.println("Testing HC-05...");
  BTSerial.println("AT");   // Send AT command
  delay(1000);

  if (BTSerial.available()) {
    Serial.println("HC-05 responding!");
  } else {
    Serial.println("HC-05 not responding - check wiring");
  }

  Serial.println("✅ Waiting for barcode scan...");
}

void loop() {
  if (BTSerial.available()) {
    barcode = BTSerial.readStringUntil('\n');
    Serial.print("📦 Barcode Received: ");
    Serial.println(barcode);

    if (barcode.length() > 0) {
      Serial.println("✅ Success!");
    }
  }
}
