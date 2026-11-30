// Arduino UNO R4 WiFi - Pinball Telemetry Sender
// TX = Pin D1 (Route through 5V -> 3.3V level shifter to CrowPanel RX)
// RX = Pin D0

String gameState = "PLAYING"; // e.g., ATTRACT, PLAYING, MULTIBALL, TILT, GAME_OVER
unsigned long score = 0;
int currentBall = 1;
int multiplier = 1;

unsigned long lastSendTime = 0;
const unsigned long sendInterval = 100; // Update display 10 times/sec

void setup() {
  Serial.begin(115200);   // USB Debug
  Serial1.begin(115200);  // Hardware UART on D0 (RX) / D1 (TX)
}

void loop() {
  // --- Replace this block with your actual pinball switch/sensor logic ---
  score += 1250;
  if (score > 50000 && gameState == "PLAYING") {
    gameState = "MULTIBALL!";
    multiplier = 3;
  }
  // -----------------------------------------------------------------------

  if (millis() - lastSendTime >= sendInterval) {
    lastSendTime = millis();
    sendPinballData();
  }
}

void sendPinballData() {
  // Packet format: STATE,SCORE,BALL,MULTIPLIER\n
  Serial1.print(gameState);
  Serial1.print(",");
  Serial1.print(score);
  Serial1.print(",");
  Serial1.print(currentBall);
  Serial1.print(",");
  Serial1.println(multiplier);
}