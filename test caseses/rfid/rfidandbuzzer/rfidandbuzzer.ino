#include <SPI.h>
#include <MFRC522.h>

#define RST_PIN 9
#define SS_PIN 10
MFRC522 rfid(SS_PIN, RST_PIN);

void setup() {
  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();

  Serial.println("Testing connection...");
  byte version = rfid.PCD_ReadRegister(rfid.VersionReg);
  if (version == 0x92) {
    Serial.println("RC522 v2 detected.");
  } else if (version == 0x91) {
    Serial.println("RC522 v1 detected.");
  } else if (version == 0x88) {
    Serial.println("Clone RC522 detected.");
  } else {
    Serial.print("Unknown RFID chip: 0x");
    Serial.println(version, HEX);
    Serial.println("RFID module not responding.");
  }
}

void loop() {}
