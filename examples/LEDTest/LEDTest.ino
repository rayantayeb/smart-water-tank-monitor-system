// Test: two green LEDs (D2, D3) and one red LED (D4).
// Each LED requires its own 220-330 ohm series resistor and GND.

void setup() {
  pinMode(2, OUTPUT);
  pinMode(3, OUTPUT);
  pinMode(4, OUTPUT);
}

void loop() {
  digitalWrite(2, HIGH);
  digitalWrite(3, LOW);
  digitalWrite(4, LOW);
  delay(1000);

  digitalWrite(2, LOW);
  digitalWrite(3, HIGH);
  delay(1000);

  digitalWrite(3, LOW);
  digitalWrite(4, HIGH);
  delay(1000);

  digitalWrite(4, LOW);
  delay(500);
}
