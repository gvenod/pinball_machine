
const uint8_t PIN_BUZZER       = A1;  // Connect piezo (+) through a 150Ω resistor 
unsigned long lastBeepTime = 0;
const unsigned long beepInterval = 5000; // 5 seconds in milliseconds


// ==========================================
// NON-BLOCKING PIEZO SOUNDER ENGINE (Pin A1)
// ==========================================
struct Note {
  uint16_t freq;     // Frequency in Hz (0 = rest/silence)
  uint16_t duration; // Duration in ms
};

// Sound Effect Melodies
const Note SFX_IDLE_CHIME[]     = {{523, 90}, {659, 90}, {784, 140}};                         // Track 1: Attract chime
const Note SFX_COIN_ACCEPTED[]  = {{988, 80}, {1319, 220}};                                   // Track 2: Classic coin ding
const Note SFX_BALL_READY[]     = {{440, 100}, {554, 100}, {659, 150}};                       // Track 3: Ready arpeggio
const Note SFX_COUNTDOWN_GO[]   = {{440, 120}, {0, 80}, {440, 120}, {0, 80}, {880, 260}};     // Track 4: 1-2-3-GO!
const Note SFX_GAME_OVER[]      = {{392, 160}, {349, 160}, {330, 160}, {262, 350}};           // Track 5: Sad descend
const Note SFX_TARGET_HIT[]     = {{784, 50}, {1047, 80}};                                    // Track 6: Fast bumper ping
const Note SFX_PENNY_RETURN[]   = {{659, 100}, {440, 180}};                                   // Track 7: Refund tone
const Note SFX_HIGH_SCORE[]     = {{523, 100}, {659, 100}, {784, 100}, {1047, 150}, {784, 100}, {1047, 300}}; // Track 10/11: Fanfare

const Note* activeMelody     = nullptr;
uint8_t     activeMelodyLen  = 0;
uint8_t     currentNoteIdx   = 0;
unsigned long noteStartTime  = 0;

void playSound(uint8_t trackId) {

  unsigned long now = millis();
  if ( (now - lastBeepTime) < beepInterval) //less than 5 interval - no need to play
    return;
  lastBeepTime = now;

  Serial.print(F("[PIEZO] Playing Track #"));
  Serial.println(trackId);

  switch (trackId) {
    case 1:  activeMelody = SFX_IDLE_CHIME;    activeMelodyLen = 3; break;
    case 2:  activeMelody = SFX_COIN_ACCEPTED; activeMelodyLen = 2; break;
    case 3:  activeMelody = SFX_BALL_READY;    activeMelodyLen = 3; break;
    case 4:  activeMelody = SFX_COUNTDOWN_GO;  activeMelodyLen = 5; break;
    case 5:  activeMelody = SFX_GAME_OVER;     activeMelodyLen = 4; break;
    case 6:  activeMelody = SFX_TARGET_HIT;    activeMelodyLen = 2; break;
    case 7:  activeMelody = SFX_PENNY_RETURN;  activeMelodyLen = 2; break;
    case 10:
    case 11: activeMelody = SFX_HIGH_SCORE;    activeMelodyLen = 6; break;
    default: return;
  }

  currentNoteIdx = 0;
  //noteStartTime  = millis();
  while (currentNoteIdx < activeMelodyLen) {
      //now = millis();
      //noteStartTime = now;
      if (activeMelody[currentNoteIdx].freq > 0) {
        tone(PIN_BUZZER, activeMelody[currentNoteIdx].freq);
      } else {
        noTone(PIN_BUZZER);
      }
      delay(activeMelody[currentNoteIdx].duration * 1.3);
      currentNoteIdx++;
  }

  noTone(PIN_BUZZER);
  activeMelody = nullptr;
  //updateAudio();
}

// // Call this every cycle in loop() so melodies advance without blocking gameplay
// void updateAudio() {
//   if (activeMelody == nullptr) return;

//   // unsigned long now = millis();
//   // if (now - lastBeepTime < beepInterval) //less than 5 interval - no need to play
//   //   return;
//   // lastBeepTime = now;

//   if (now - noteStartTime >= activeMelody[currentNoteIdx].duration) {
//     currentNoteIdx++;
//     if (currentNoteIdx >= activeMelodyLen) {
//       noTone(PIN_BUZZER);
//       activeMelody = nullptr;
//       return;
//     }

//     noteStartTime = now;
//     if (activeMelody[currentNoteIdx].freq > 0) {
//       tone(PIN_BUZZER, activeMelody[currentNoteIdx].freq);
//     } else {
//       noTone(PIN_BUZZER);
//     }
//   }
// }

// Pinball-style startup melody (frequencies in Hz, 0 = rest)
int melody[] = { 523, 659, 784, 1047, 784, 1047 };
// Note durations in milliseconds
int noteDurations[] = { 120, 120, 120, 240, 120, 400 };
int totalNotes = 6;

void piezo_sounder_setup() {
  pinMode(PIN_BUZZER, OUTPUT);

  for (int i = 0; i < totalNotes; i++) {
    if (melody[i] > 0) {
      tone(PIN_BUZZER, melody[i], noteDurations[i]);
    }
    // Pause slightly longer than the note duration so notes don't blur together
    delay(noteDurations[i] * 1.3);
    noTone(PIN_BUZZER);
  }

  Serial.println("Piezo Sounder Ready...");
}

// void piezo_sounder_setup() {
//   playSound(1);
//   updateAudio();
  
// }

void piezo_sounder_play(GameState currentState) {
  switch (currentState) {
    case STATE_ATTRACT:
      playSound(1);
      //updateAudio();
      break;

    case STATE_LAUNCH_READY:
      playSound(2);
      //updateAudio();
      break;
    
    case STATE_BALL_IN_PLAY:
      playSound(4);
      //updateAudio();
      break;

    case STATE_BALL_DRAINED:
      playSound(5);
      //updateAudio();
      break;

    case STATE_GAME_OVER:
      playSound(5);
      //updateAudio();
      break;
  }
}

void playMusicBell() {
  Serial.println("[AUDIO] *DING!* (Bell Sound)");
  tone(PIN_BUZZER, 1046, 80);
  // Pause slightly longer than the note duration so notes don't blur together
  delay(80 * 1.3);
  noTone(PIN_BUZZER);
  //playSound(3);
}

void playMusicNoPointHit() {
  Serial.println("[AUDIO] *THUD/BOING!* (No-Point Bumper Sound)");
  tone(PIN_BUZZER, 220, 50);
  // Pause slightly longer than the note duration so notes don't blur together
  delay(50 * 1.3);
  noTone(PIN_BUZZER);
  //playSound(4);
}

void playMusicMultiplierUp() {
  Serial.println("[AUDIO] *CHIME-CHIME!* (Multiplier Up Fanfare)");
  tone(PIN_BUZZER, 880, 100);
  delay(100);
  tone(PIN_BUZZER, 1318, 200);
  // Pause slightly longer than the note duration so notes don't blur together
  delay(200 * 1.3);
  noTone(PIN_BUZZER);
  //playSound(6);
}

// void playMusicAttract() {
//   Serial.println("[AUDIO] Playing Attract Jingle...");
//   //tone(PIN_BUZZER, 440, 150);
//   playSound(1);
// }

// void playMusicLaunchReady() {
//   Serial.println("[AUDIO] Playing Ready Beep...");
//   //tone(PIN_BUZZER, 587, 200);
//   playSound(2);
// }

void playMusicTimeout() {
  Serial.println("[AUDIO] *BZZT-BZZT!* (Timeout Alarm)");
  tone(PIN_BUZZER, 150, 150);
  delay(180);
  tone(PIN_BUZZER, 150, 150);
  // Pause slightly longer than the note duration so notes don't blur together
  delay(150 * 1.3);
  noTone(PIN_BUZZER);
  //playSound(6);
}

// void playMusicDrain() {
//   Serial.println("[AUDIO] *Womp-womp* (Ball Drain Sound)");
//   tone(PIN_BUZZER, 300, 200);
//   delay(200);
//   tone(PIN_BUZZER, 200, 300);
//   //playSound(6);
// }

// void playMusicGameOver() {
//   Serial.println("[AUDIO] Playing Game Over Tune...");
//   tone(PIN_BUZZER, 392, 150);
//   delay(160);
//   tone(PIN_BUZZER, 330, 150);
//   delay(160);
//   tone(PIN_BUZZER, 261, 400);
//   //playSound(6);
// }
