#include <SoftwareSerial.h>

//TXD	-Pin 2 (via 1kΩ resistor)
//RXD	-Pin 3 (via voltage divider: 1kΩ + 2kΩ)
SoftwareSerial bluetooth(2, 3); // RX, TX

void setup() {
  Serial.begin(9600);         // Serial Monitor
  bluetooth.begin(9600);      // HC-05 default baud rate

  Serial.println("Arduino ready. Waiting for Bluetooth data...");
  bluetooth.println("Bluetooth connected to Arduino.");
}

void loop() {
  // Read from Bluetooth and print to Serial Monitor
  if (bluetooth.available()) {
    char btData = bluetooth.read();
    Serial.print("From Bluetooth: ");
    Serial.println(btData);

    // Echo back to mobile
    bluetooth.print("You sent: ");
    bluetooth.println(btData);
  }

  // Read from Serial Monitor and send to Bluetooth
  if (Serial.available()) {
    char pcData = Serial.read();
    bluetooth.print("From Serial: ");
    bluetooth.println(pcData);
  }
}
