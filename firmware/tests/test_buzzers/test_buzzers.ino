// Hardware test 2: two active buzzers on GPIO 19 and GPIO 21
// Expected: buzzer 1 beeps, then buzzer 2 beeps, repeating.
void setup() {
  pinMode(19, OUTPUT);
  pinMode(21, OUTPUT);
}
void loop() {
  digitalWrite(19, HIGH); delay(300); digitalWrite(19, LOW); delay(500);
  digitalWrite(21, HIGH); delay(300); digitalWrite(21, LOW); delay(1000);
}
