const int active_buzzerPin = 8;
const int passive_piezoPin = 9;

void init_update_active_piezo() {
  pinMode(active_buzzerPin, OUTPUT);
}

void update_active_piezo() {
  digitalWrite(active_buzzerPin, HIGH); // Turn buzzer ON
  delay(500);
  digitalWrite(active_buzzerPin, LOW);  // Turn buzzer OFF
  delay(1000);
}

void update_passive_piezo() {
  tone(passive_piezoPin, 2700); // 2700 Hz (typical piezo resonant frequency)
  delay(500);
  noTone(passive_piezoPin);     // Stop sound
  delay(1000);
}

void setup() {
  // No pinMode needed for tone() passive piezo

  init_update_active_piezo();
}

void loop() {
  update_active_piezo();
  delay(500);
  update_passive_piezo();

  //wait
  delay(2000);
}