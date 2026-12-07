
#include "ArduinoGraphics.h"
#include "Arduino_LED_Matrix.h"

ArduinoLEDMatrix matrix;

void onboard_matrix_setup() {
  // Initialize onboard 12x8 LED Matrix
  matrix.begin();
  matrix.beginDraw();
  matrix.stroke(0xFFFFFFFF);
  matrix.textFont(Font_4x6);
  matrix.beginText(0, 1, 0xFFFFFF);
  matrix.println("PIN");
  matrix.endText();
  matrix.endDraw();

  Serial.println("Onboard 12x8 LED Matrix Ready...");
}

void showMatrixText(const String& shortText) {
  matrix.beginDraw();
  matrix.stroke(0xFFFFFFFF);
  matrix.textScrollSpeed(60);
  matrix.textFont(Font_5x7);
  matrix.beginText(0, 1, 0xFFFFFF);
  matrix.println("  " + shortText + "  ");
  matrix.endText(SCROLL_LEFT);
  matrix.endDraw();
}
