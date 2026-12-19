// Hardware test 1: push button on GPIO 4 (to GND, INPUT_PULLUP)
// Expected: Serial Monitor (115200) prints 1 when released, 0 when pressed.
void setup() {
  Serial.begin(115200);
  pinMode(4, INPUT_PULLUP);
}
void loop() {
  Serial.println(digitalRead(4));
  delay(200);
}
