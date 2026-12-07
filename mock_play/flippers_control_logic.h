#include <Servo.h>

const int LEFT_BTN_INPUT_PIN    = 2;
const int RIGHT_BTN_INPUT_PIN   = 3;

const int LEFT_SERVO_OUTPUT_PIN  = 9;
const int RIGHT_SERVO_OUTPUT_PIN = 10;

// Adjust angles to match left/right mounting orientation
const int LEFT_SERVO_REST_ANGLE    = 20;
const int LEFT_SERVO_ACTIVE_ANGLE  = 160;

const int RIGHT_SERVO_REST_ANGLE   = 20;
const int RIGHT_SERVO_ACTIVE_ANGLE = 160;

Servo leftServo;
Servo rightServo;

void flippers_setup() {
  Serial.println("\nflippers setup...");
  pinMode(LEFT_BTN_INPUT_PIN, INPUT_PULLUP); // pull-up resistor -  10K
  pinMode(RIGHT_BTN_INPUT_PIN, INPUT_PULLUP); // pull-up resistor - 10K

  leftServo.attach(LEFT_SERVO_OUTPUT_PIN);
  rightServo.attach(RIGHT_SERVO_OUTPUT_PIN);

  leftServo.write(LEFT_SERVO_REST_ANGLE);
  rightServo.write(RIGHT_SERVO_REST_ANGLE);
}

void flippers_loop() {
  bool leftPressed  = (digitalRead(LEFT_BTN_INPUT_PIN) == LOW);
  bool rightPressed = (digitalRead(RIGHT_BTN_INPUT_PIN) == LOW);

  leftServo.write(leftPressed ? LEFT_SERVO_ACTIVE_ANGLE : LEFT_SERVO_REST_ANGLE);
  rightServo.write(rightPressed ? RIGHT_SERVO_ACTIVE_ANGLE : RIGHT_SERVO_REST_ANGLE);

  delay(15); // Debounce & servo frame pacing
}
