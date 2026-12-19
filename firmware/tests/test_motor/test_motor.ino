// Hardware test 3: vibration motor switched by NPN transistor on GPIO 18
// Expected: short vibration every 1.5 s.
void setup() {
  pinMode(18, OUTPUT);
}
void loop() {
  digitalWrite(18, HIGH); delay(300);
  digitalWrite(18, LOW);  delay(1500);
}
