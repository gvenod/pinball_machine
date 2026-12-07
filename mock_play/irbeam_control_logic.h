const int beamPin = 11;       // Receiver signal wire connected to Digital Pin 2
//const int ledPin = 11;       // Built-in Arduino LED for visual feedback

int lastState = HIGH;        // HIGH = beam intact, LOW = beam broken

void irbeam_setup() {  
  // Enable internal pull-up resistor (required for open-collector IR receivers)
  pinMode(beamPin, INPUT_PULLUP);
  //pinMode(ledPin, OUTPUT);
  
  Serial.println("IR Break-Beam Sensor Ready...");
}

int check_irbeam_status() {
  //Serial.println("ir beam loop - reading current state...");
  int currentState = digitalRead(beamPin);

  // Detect the exact moment the beam is broken (HIGH -> LOW)
  if (currentState == LOW && lastState == HIGH) {
    Serial.println("Beam Broken! (Coin/Ball/Object Detected)");
    //digitalWrite(ledPin, HIGH);
    
    // --- ADD YOUR ACTION HERE ---
    // e.g., add points, trigger a diverter, or send a WiFi event
    
  } 
  // Detect when the object clears the beam (LOW -> HIGH)
  else if (currentState == HIGH && lastState == LOW) {
    Serial.println("Beam Restored.");
    //digitalWrite(ledPin, LOW);
    return 1;
  }

  lastState = currentState;
  return 0;
}