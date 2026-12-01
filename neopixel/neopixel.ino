#include <Adafruit_NeoPixel.h>

#define LED_PIN   A2    // Works natively with Adafruit_NeoPixel
#define NUM_LEDS  160    // Match your strip length
const int photoPin = A0;

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);

  strip.begin();
  strip.setBrightness(100);

  // Optional: Unlock 14-bit ADC resolution (0 to 16383)
  // Comment this line out for standard 10-bit (0 to 1023)
  analogReadResolution(14); 

}

void loop() {

  int rawValue = analogRead(photoPin);
  
  // Convert raw value to actual voltage (5.0V reference)
  float voltage = rawValue * (5.0 / 16383.0); // Use 1023.0 if 10-bit

  Serial.print("Light Raw Value: ");
  Serial.print(rawValue);
  Serial.print(" | Voltage: ");
  Serial.print(voltage, 2);
  Serial.println(" V");

  strip.fill(strip.Color(255, 0, 0)); // Red
  strip.show();
  delay(500);

  strip.fill(strip.Color(0, 255, 0)); // Green
  strip.show();
  delay(500);

  strip.fill(strip.Color(0, 0, 255)); // Blue
  strip.show();
  delay(500);
}