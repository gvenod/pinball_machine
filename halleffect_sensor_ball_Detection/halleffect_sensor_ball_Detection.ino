// Hall Effect magnetic Sensor for Ball Detection - 3144E, A3144 5V Digital Output 

const int hallPin = 2;       // Digital output pin from A3144
const int ledPin = 13;       // Built-in Arduino LED for visual testing

int lastState = HIGH;        // A3144 rests HIGH when no magnet is present
unsigned long lastTriggerTime = 0;
const unsigned long debounceDelay = 50; // 50ms debounce to ignore coil interference

void setup() {
  Serial.begin(9600);
  
  // Enable internal pull-up resistor (required for bare A3144 open-collector output)
  pinMode(hallPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  
  Serial.println("A3144 Hall Sensor Ready...");
}

void loop() {
  int currentState = digitalRead(hallPin);

  // Check if the magnet just arrived (state changed from HIGH to LOW)
  if (currentState == LOW && lastState == HIGH) {
    if (millis() - lastTriggerTime > debounceDelay) {
      Serial.println("Magnet Detected! (Switch Closed)");
      digitalWrite(ledPin, HIGH);
      
      // --- ADD YOUR PINBALL ACTION HERE ---
      // e.g., trigger a solenoid, add score, or play a sound
      
      lastTriggerTime = millis();
    }
  } 
  // Check if the magnet moved away (state changed from LOW to HIGH)
  else if (currentState == HIGH && lastState == LOW) {
    Serial.println("Magnet Removed (Switch Open)");
    digitalWrite(ledPin, LOW);
  }

  lastState = currentState;
}