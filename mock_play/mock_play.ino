
#include "common.h"

#include "persistent_storage.h"

#include "onboard_matrix.h"
#include "piezo_sounder_control.h"

#include "led_control_logic.h"

#include "irbeam_control_logic.h"

#include "flippers_control_logic.h"

#include "wifi_udp_control.h"


// ==========================================
// GAME VARIABLES & TIMERS
// ==========================================
GameState currentState = STATE_ATTRACT;

// int ballsRemaining = 3;
const int MAX_MULTIPLIER = 5;
const int HITS_PER_MULTIPLIER = 3; 

// Timeout settings
const unsigned long INACTIVITY_TIMEOUT_MS = 10000; // 60 seconds without a switch hit
unsigned long lastActivityTime = 0;

// Non-blocking timer variables
unsigned long lastBlinkTime = 0;
bool ledToggle = false;
unsigned long stateTimer = 0;

// ==========================================
// SETUP
// ==========================================
void setup() {
  Serial.begin(115200);

  flippers_setup();
  led_setup();
  onboard_matrix_setup();
  irbeam_setup();
  piezo_sounder_setup();
  wifi_udp_setup();

   // Check for unclean shutdown / power loss before entering STATE
  loadAndRecoverPersistentState(); //retrive high scroe from storage

  printControls();
  enterState(STATE_ATTRACT);
}

// ==========================================
// MAIN LOOP
// ==========================================
void loop() {
  handleButtonInputs();
  //handleMockInputs();
  updateStateBehavior();
}

// ==========================================
// STATE TRANSITION MANAGER
// ==========================================
void enterState(GameState newState) {
  currentState = newState;
  stateTimer = millis();
  lastActivityTime = millis(); // Reset inactivity timer on any state change
  resetLights();

  showMatrixText(getStateName(newState));
  piezo_sounder_play(newState);

  Serial.print("\n[STATE CHANGE] -> ");

  switch (currentState) {
    case STATE_ATTRACT:
      Serial.println("ATTRACT MODE (Press 's' to Start Game)");
      //playMusicAttract();
      break;

    case STATE_LAUNCH_READY:
      Serial.print("LAUNCH READY | Ball ");
      // Serial.print(4 - ballsRemaining);
      Serial.println(" of 3 (Press 'l' to Launch Ball)");
      //digitalWrite(PIN_LED_PLAY, HIGH);
      //playMusicLaunchReady();
      break;

    case STATE_BALL_IN_PLAY:
      Serial.println("BALL IN PLAY ('b'=Bell, 'n'=No-Pt Hit, 'd'=Drain, 't'=Timeout)");
      stats.timeLeft  = 60;
      updateMultiplierLights();
      break;

    case STATE_BALL_DRAINED:
      Serial.println("BALL DRAINED!");
      //playMusicDrain();
      stats.multiplier = 1;
      stats.bellHits = 0;
      // ballsRemaining--;
      break;

    case STATE_GAME_OVER:
      Serial.print("GAME OVER | Final Score: ");
      Serial.println(stats.currentScore);
      if(stats.highScore < stats.currentScore)
        stats.highScore = stats.currentScore;
        savePersistentState(false);

      Serial.println("Press 'r' to Reset to Attract Mode");
      break;
  }
}

// ==========================================
// CONTINUOUS STATE BEHAVIORS (NON-BLOCKING)
// ==========================================
unsigned long previousMillis = 0;
const unsigned long interval = 1000; // 1 second (1000 ms)

void updateStateBehavior() {
  unsigned long currentMillis = millis();

  led_play(currentState);
  wifi_update_display(currentState);

  switch (currentState) {
    case STATE_ATTRACT:
      if( check_irbeam_status() == 1) {//coin detection 
        enterState(STATE_LAUNCH_READY);
      }
      break;

    case STATE_LAUNCH_READY:
      if (currentMillis - lastBlinkTime >= 150) {
        lastBlinkTime = currentMillis;
        ledToggle = !ledToggle;
        //digitalWrite(PIN_LED_PLAY, ledToggle);
      }
      // Auto-launch timeout if player walks away before plunging
      if (currentMillis - lastActivityTime >= INACTIVITY_TIMEOUT_MS) {
        Serial.println("\n[TIMEOUT] Launch timeout! Auto-launching ball...");
        enterState(STATE_BALL_IN_PLAY);
      }
      break;

    case STATE_BALL_IN_PLAY:

      if (currentMillis - stateTimer >= 60000) {
          enterState(STATE_GAME_OVER);
          break;
      }

      if (currentMillis - previousMillis >= interval) {
        previousMillis = currentMillis; // Reset timer for the next second
        stats.timeLeft--;                   // Decrement timeleft by 1
        stats.currentScore++;         //increase score for continue playing
      }

      flippers_loop(); //flippers control active.
    
      // Pulse multiplier LED
      if (stats.multiplier > 1 && (currentMillis - lastBlinkTime >= (600 / stats.multiplier))) {
        lastBlinkTime = currentMillis;
        ledToggle = !ledToggle;
        //digitalWrite(PIN_LED_MULTIPLIER, ledToggle);
      }
      // Check for stuck ball / player inactivity timeout
      // if (currentMillis - lastActivityTime >= INACTIVITY_TIMEOUT_MS) {
      //   triggerTimeout();
      // }
      break;

    case STATE_BALL_DRAINED:
      if (currentMillis - stateTimer >= 5000) {
        // if (ballsRemaining > 0) {
        //   enterState(STATE_LAUNCH_READY);
        // } else {
          enterState(STATE_GAME_OVER);
        // }
      }
      break;

    case STATE_GAME_OVER:
      if (currentMillis - stateTimer >= 10000) {
        enterState(STATE_ATTRACT);
      }
      break;
  }
}

// ==========================================
// GAMEPLAY MECHANICS (HITS & TIMEOUTS)
// ==========================================
void registerBellHit() {
  if (currentState != STATE_BALL_IN_PLAY) {
    Serial.println("[IGNORED] Bell hit ignored - Ball is not in play.");
    return;
  }

  lastActivityTime = millis(); // Reset inactivity timer
  stats.bellHits++;
  
  if (stats.bellHits % HITS_PER_MULTIPLIER == 0 && stats.multiplier < MAX_MULTIPLIER) {
    stats.multiplier++;
    Serial.print(">>> MULTIPLIER INCREASED TO ");
    Serial.print(stats.multiplier);
    Serial.println("X! <<<");
    playMusicMultiplierUp();
  } else {
    playMusicBell();
  }

  unsigned long basePoints = 100;
  unsigned long pointsEarned = basePoints * stats.multiplier;
  stats.currentScore += pointsEarned;

  updateMultiplierLights();

  Serial.print("[BELL HIT #");
  Serial.print(stats.bellHits);
  Serial.print("] +");
  Serial.print(pointsEarned);
  Serial.print(" pts (");
  Serial.print(stats.multiplier);
  Serial.print("x) | Total Score: ");
  Serial.println(stats.currentScore);
}

void registerNoPointHit() {
  if (currentState != STATE_BALL_IN_PLAY) {
    Serial.println("[IGNORED] Hit ignored - Ball is not in play.");
    return;
  }

  lastActivityTime = millis(); // Keeps ball alive without adding points
  playMusicNoPointHit();
  flashPlayLight();

  Serial.print("[NO-POINT HIT] +0 pts | Inactivity timer reset | Score: ");
  Serial.println(stats.currentScore);
}

void triggerTimeout() {
  if (currentState == STATE_BALL_IN_PLAY) {
    Serial.println("\n[TIMEOUT] Ball search failed / Inactivity limit reached!");
    playMusicTimeout();
    enterState(STATE_BALL_DRAINED);
  } else if (currentState == STATE_LAUNCH_READY) {
    Serial.println("\n[TIMEOUT] Launch timeout triggered manually! Auto-launching...");
    enterState(STATE_BALL_IN_PLAY);
  } else {
    Serial.println("[IGNORED] Timeout only applies during Launch Ready or Ball In Play.");
  }
}

// ==========================================
// Button INPUTS
// ==========================================
void handleButtonInputs() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();

    switch (cmd) {
      case 's': // Start Game
        if (currentState == STATE_ATTRACT || currentState == STATE_GAME_OVER) {
          stats.currentScore = 1;
          stats.multiplier = 1;
          stats.bellHits = 1;
          // ballsRemaining = 1;
          enterState(STATE_LAUNCH_READY);
        }
        break;

      case 'l': // Launch Ball
        if (currentState == STATE_LAUNCH_READY) {
          enterState(STATE_BALL_IN_PLAY);
        }
        break;

      case 'b': // Bell Hit (Points + Multiplier)
        registerBellHit();
        break;

      case 'n': // No-Point Hit (Slingshot/Switch with 0 pts, resets timeout)
        registerNoPointHit();
        break;

      case 't': // Force Timeout
        triggerTimeout();
        break;

      case 'd': // Drain Ball
        if (currentState == STATE_BALL_IN_PLAY) {
          enterState(STATE_BALL_DRAINED);
        }
        break;

      case 'r': // Force Reset
        enterState(STATE_ATTRACT);
        break;
    }
  }
}

// ==========================================
// MOCK INPUTS VIA SERIAL MONITOR
// ==========================================
// void handleMockInputs() {
//   if (Serial.available() > 0) {
//     char cmd = Serial.read();

//     switch (cmd) {
//       case 's': // Start Game
//         if (currentState == STATE_ATTRACT || currentState == STATE_GAME_OVER) {
//           score = 0;
//           multiplier = 1;
//           bellHits = 0;
//           ballsRemaining = 1;
//           enterState(STATE_LAUNCH_READY);
//         }
//         break;

//       case 'l': // Launch Ball
//         if (currentState == STATE_LAUNCH_READY) {
//           enterState(STATE_BALL_IN_PLAY);
//         }
//         break;

//       case 'b': // Bell Hit (Points + Multiplier)
//         registerBellHit();
//         break;

//       case 'n': // No-Point Hit (Slingshot/Switch with 0 pts, resets timeout)
//         registerNoPointHit();
//         break;

//       case 't': // Force Timeout
//         triggerTimeout();
//         break;

//       case 'd': // Drain Ball
//         if (currentState == STATE_BALL_IN_PLAY) {
//           enterState(STATE_BALL_DRAINED);
//         }
//         break;

//       case 'r': // Force Reset
//         enterState(STATE_ATTRACT);
//         break;
//     }
//   }
// }

void printControls() {
  Serial.println("==========================================");
  Serial.println("   PINBALL FSM MOCK TESTER INITIALIZED    ");
  Serial.println("==========================================");
  Serial.println("Send commands via Serial Monitor (115200):");
  Serial.println("  's' -> Start Game");
  Serial.println("  'l' -> Launch Ball");
  Serial.println("  'b' -> Hit Bell (+Points & Multiplier)");
  Serial.println("  'n' -> No-Point Hit (+0 pts, Resets Timeout)");
  Serial.println("  't' -> Trigger Timeout (Auto-Launch or Drain)");
  Serial.println("  'd' -> Drain Ball");
  Serial.println("  'r' -> Force Reset to Attract Mode");
  Serial.println("==========================================");
}
