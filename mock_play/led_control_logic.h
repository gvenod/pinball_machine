#include <FastLED.h>

// ==========================================
// WS2812B LED STRIP CONFIGURATION
// ==========================================

//Each state gets a distinct, non-blocking RGB lighting sequence (updateLEDs) plus instant visual flash effects (flashTargetHitLEDs and celebrateHighScoreLEDs):
//• STATE_IDLE: Smooth rainbow attract wave.
//• STATE_READY: Pulsing amber/yellow beacon ("Load ball").
//• STATE_BALL_IN_PLUNGER: Running green chase toward the playfield ("Pull plunger").
//• STATE_BALL_IN_PLAY: Dynamic cyan/blue energy pulse that flashes bright gold/white on every target hit.
//• STATE_GAMEOVER: Crimson fade for standard game over, or fast multicolor strobe if a new high score was set.


// Non-blocking LED animation state trackers
unsigned long lastLedFrameTime = 0;
unsigned long targetFlashUntil = 0;
uint8_t       ledAnimStep      = 0;


#define LED_PIN 6     // Data pin connected to DIN - // Cabinet LED strip / relay WS2812B Data Pin (via 330-ohm resistor)
#define NUM_LEDS    160    // Change to match your strip length
#define BRIGHTNESS  100   // 0-255 (keep lower to save power)

CRGB leds[NUM_LEDS];

void led_setup() {
  Serial.println("\n led setup...");
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);

  fill_solid(leds, NUM_LEDS, CRGB::Blue);
  FastLED.show();

  Serial.println("WS2812B LED Strip Ready...");
}

// Non-blocking WS2812B Animation Engine
// patternId: 1=IDLE, 2=READY, 3=PLUNGER, 4=IN_PLAY, 5=GAMEOVER_NORMAL, 6=GAMEOVER_HIGHSCORE
void updateLEDs(uint8_t patternId) {
  unsigned long now = millis();
  if (now - lastLedFrameTime < 30) return; // ~33 FPS smooth animation
  lastLedFrameTime = now;
  ledAnimStep++;

  // Instant target-hit flash override during gameplay
  if (patternId == 4 && now < targetFlashUntil) {
    fill_solid(leds, NUM_LEDS, CRGB::Gold);
    FastLED.show();
    return;
  }

  switch (patternId) {
    case 1: // STATE_IDLE: Rainbow attract wave
      fill_rainbow(leds, NUM_LEDS, ledAnimStep * 2, 7);
      break;

    case 2: { // STATE_READY: Pulsing Amber ("Load Ball")
      uint8_t breath = beatsin8(30, 40, 255);
      fill_solid(leds, NUM_LEDS, CHSV(32, 255, breath));
      break;
    }

    case 3: { // STATE_BALL_IN_PLUNGER: Green launch chase
      fadeToBlackBy(leds, NUM_LEDS, 60);
      uint16_t pos = ledAnimStep % NUM_LEDS;
      leds[pos] = CRGB::LimeGreen;
      break;
    }

    case 4: { // STATE_BALL_IN_PLAY: Energetic Cyan/Blue wave
      uint8_t pulse = beatsin8(60, 80, 255);
      fill_solid(leds, NUM_LEDS, CHSV(140, 220, pulse));
      leds[ledAnimStep % NUM_LEDS] = CRGB::White;
      break;
    }

    case 5: { // STATE_GAMEOVER (Standard): Red pulse
      uint8_t dim = beatsin8(20, 30, 200);
      fill_solid(leds, NUM_LEDS, CRGB(dim, 0, 0));
      break;
    }

    case 6: { // STATE_GAMEOVER (New High Score): Fast party confetti strobe
      fadeToBlackBy(leds, NUM_LEDS, 40);
      leds[random16(NUM_LEDS)] += CHSV(random8(), 200, 255);
      break;
    }
  }

  FastLED.show();
}

void led_play(GameState currentState) {
  switch (currentState) {
    case STATE_ATTRACT:
      updateLEDs(1);
      break;

    case STATE_LAUNCH_READY:
      updateLEDs(2);
      break;
    
    case STATE_BALL_IN_PLAY:
      updateLEDs(3);
      break;

    case STATE_BALL_DRAINED:
      updateLEDs(4);
      break;

    case STATE_GAME_OVER:
      updateLEDs(5);
      break;
  }
}

void resetLights() {
  // digitalWrite(PIN_LED_ATTRACT, LOW);
  // digitalWrite(PIN_LED_PLAY, LOW);
  // digitalWrite(PIN_LED_MULTIPLIER, LOW);
  // digitalWrite(PIN_LED_GAMEOVER, LOW);
}

void flashPlayLight() {
  // digitalWrite(PIN_LED_PLAY, LOW);
  // delay(40);
  // digitalWrite(PIN_LED_PLAY, HIGH);
}

void updateMultiplierLights() {
  // digitalWrite(PIN_LED_MULTIPLIER, multiplier > 1 ? HIGH : LOW);
}