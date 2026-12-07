
#ifndef PROJECT_COMMON_H
#define PROJECT_COMMON_H

#include <Arduino.h>

// struct ScoreboardData {
//   // System state (for border/banner color themes)
//   String   state        = "STATE_ATTRACT";
//   bool     systemHealth = true;

//   // Row 1 (3 Sections)
//   String   playerName   = "PLAYER 1";
//   uint8_t  multiplier   = 1;
//   uint32_t bonusPoints  = 0;
//   uint16_t timeLeft     = 60;

//   // Row 2 (1 Section)
//   uint32_t currentScore = 0;

//   // Row 3 (1 Section)
//   String   bannerMsg    = "INSERT 1 PENNY TO START";

//   // Row 4 (4 Sections)
//   uint32_t highScore    = 1000;
//   uint16_t bellHits     = 0;
//   uint16_t bumperHits   = 0;
//   uint16_t pathHits     = 0;
// };

// ScoreboardData boardData;

struct GameStats {
  uint32_t currentScore = 0;
  uint32_t highScore = 600; 
  
  uint8_t  multiplier = 1; // point multiplier
  uint16_t bellHits   = 0; // target hits

  uint8_t timeLeft = 60;
};
GameStats stats;

// ==========================================
// STATE MACHINE DEFINITIONS
// ==========================================
enum GameState {
  STATE_ATTRACT, // STATE_IDLE
  STATE_LAUNCH_READY,
  STATE_BALL_IN_PLAY,
  STATE_BALL_DRAINED,
  STATE_GAME_OVER
};

String getStateName(GameState s) {
  //    case STATE_BALL_IN_PLUNGER: return "STATE_BALL_IN_PLUNGER";
  switch (s) {
    case STATE_ATTRACT:            return "STATE_ATTRACT";
    case STATE_LAUNCH_READY:       return "STATE_LAUNCH_READY";
    case STATE_BALL_IN_PLAY:       return "STATE_BALL_IN_PLAY";
    case STATE_BALL_DRAINED:       return "STATE_BALL_DRAINED";
    case STATE_GAME_OVER:          return "STATE_GAME_OVER";
    default:                       return "STATE_UNKNOWN";
  }
}

String getDisplayFormat(GameState s) {
  String payload = "STATE:" + getStateName(s) + 
                   ",SCORE:" + String(stats.currentScore) + 
                   ",HSCORE:" + String(stats.highScore) +
                   ",HITS:" + String(stats.bellHits) +
                   ",MULTIPLER:" + String(stats.highScore) + 
                   ",TIMELEFT:" + String(stats.timeLeft);
  return payload;
}

#endif