char val = 0;

void setup() {
  pinMode(13, OUTPUT);
  Serial.begin(9600);         // This will be used for Bluetooth HC-05
  Serial.println("Bluetooth ready");
}

void loop() {
  // Read from Bluetooth (connected to Serial)
  if (Serial.available()) {
    val = Serial.read();
    Serial.println(val);      // Echo received char

    // LED control
    if (val == '1') {
      digitalWrite(13, HIGH);
    } else if (val == '2') {
      digitalWrite(13, LOW);
    }
  }

  delay(100);
}
