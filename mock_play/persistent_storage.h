
#include <Arduino.h>
#include <EEPROM.h>

struct PersistentMemory {
  uint16_t magicHeader;
  bool     pennyEscrowed;
  uint32_t savedHighScore;
};

const uint16_t EEPROM_MAGIC = 0xBEEF;
const int      EEPROM_ADDR  = 0;

PersistentMemory nvMem;

// ==========================================
// EEPROM POWER-LOSS RECOVERY HELPERS
// ==========================================
void savePersistentState(bool escrowActive) {
  nvMem.magicHeader    = EEPROM_MAGIC;
  nvMem.pennyEscrowed  = escrowActive;
  nvMem.savedHighScore = stats.highScore;
  EEPROM.put(EEPROM_ADDR, nvMem);
}

void loadAndRecoverPersistentState() {
  EEPROM.get(EEPROM_ADDR, nvMem);
  
  if (nvMem.magicHeader != EEPROM_MAGIC) {
    // First-time boot initialization
    //stats.highScore = 600;
    savePersistentState(false);
  } else {
    stats.highScore = nvMem.savedHighScore;
    // Check if previous game crashed or lost power while holding a penny
    if (nvMem.pennyEscrowed) {
      Serial.println(F("[RECOVERY] Power loss/crash detected during active session!"));
      //returnPenny();
      savePersistentState(false);
    }
  }

}
