#define LGFX_USE_V1

#include <WiFi.h>
#include <WiFiUdp.h>

#include <Wire.h>

#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>

#include <ArduinoJson.h>

WiFiUDP udp;

const char* apSSID = "PinballDisplay";
const char* apPASS = "pinball123";
const unsigned int localPort = 4210;

char packetBuffer[512];

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_RGB _panel_instance;
  lgfx::Bus_RGB   _bus_instance;

public:
    LGFX(void) {
    {
      auto cfg = _panel_instance.config();
      cfg.memory_width  = 800;
      cfg.memory_height = 480;
      cfg.panel_width   = 800;
      cfg.panel_height  = 480;
      cfg.offset_x      = 0;
      cfg.offset_y      = 0;
      _panel_instance.config(cfg);
    }
    {
      auto cfg = _panel_instance.config_detail();
      cfg.use_psram = 1;
      _panel_instance.config_detail(cfg);
    }
    {
      auto cfg = _bus_instance.config();
      cfg.panel = &_panel_instance;

      // CrowPanel Advance 7.0" v1.3 - v1.5 RGB Pins
      cfg.pin_d0  = GPIO_NUM_21; // B0
      cfg.pin_d1  = GPIO_NUM_47; // B1
      cfg.pin_d2  = GPIO_NUM_48; // B2
      cfg.pin_d3  = GPIO_NUM_45; // B3
      cfg.pin_d4  = GPIO_NUM_38; // B4

      cfg.pin_d5  = GPIO_NUM_9;  // G0
      cfg.pin_d6  = GPIO_NUM_10; // G1
      cfg.pin_d7  = GPIO_NUM_11; // G2
      cfg.pin_d8  = GPIO_NUM_12; // G3
      cfg.pin_d9  = GPIO_NUM_13; // G4
      cfg.pin_d10 = GPIO_NUM_14; // G5

      cfg.pin_d11 = GPIO_NUM_7;  // R0
      cfg.pin_d12 = GPIO_NUM_17; // R1
      cfg.pin_d13 = GPIO_NUM_18; // R2
      cfg.pin_d14 = GPIO_NUM_3;  // R3
      cfg.pin_d15 = GPIO_NUM_46; // R4

      cfg.pin_henable = GPIO_NUM_42;
      cfg.pin_vsync   = GPIO_NUM_41;
      cfg.pin_hsync   = GPIO_NUM_40;
      cfg.pin_pclk    = GPIO_NUM_39;

      cfg.freq_write        = 14000000;
      cfg.hsync_polarity    = 0;
      cfg.hsync_front_porch = 8;
      cfg.hsync_pulse_width = 4;
      cfg.hsync_back_porch  = 8;

      cfg.vsync_polarity    = 0;
      cfg.vsync_front_porch = 8;
      cfg.vsync_pulse_width = 4;
      cfg.vsync_back_porch  = 8;

      cfg.pclk_idle_high    = 1;

      _bus_instance.config(cfg);
    }
    _panel_instance.setBus(&_bus_instance);
    setPanel(&_panel_instance);
  }
};

LGFX lcd;
LGFX_Sprite canvas(&lcd);

// ==========================================
// DATA STRUCTURE FOR 9-SECTION SCOREBOARD
// ==========================================
struct ScoreboardData {
  // System state (for border/banner color themes)
  String   state        = "STATE_ATTRACT";
  bool     systemHealth = true;

  // Row 1 (3 Sections)
  String   playerName   = "PLAYER 1";
  uint8_t  multiplier   = 1;
  uint32_t bonusPoints  = 0;
  uint16_t timeLeft     = 60;

  // Row 2 (1 Section)
  uint32_t currentScore = 0;

  // Row 3 (1 Section)
  String   bannerMsg    = "INSERT 1 PENNY TO START";

  // Row 4 (4 Sections)
  uint32_t highScore    = 1000;
  uint16_t bellHits     = 0;
  uint16_t bumperHits   = 0;
  uint16_t pathHits     = 0;
};

ScoreboardData boardData;

void parsePacket(String msg) {

  // Serial.printf("parsePacket\n");
  // Serial.printf(msg.c_str());
  //Serial.printf(msg);
  // Expected format: "SCORE:12500,BALL:2,STATUS:MULTIBALL"
  // String payload = "STATE:" + getStateName(s) + 
  //                  ",SCORE:" + String(stats.currentScore) + 
  //                  ",HSCORE:" + String(stats.highScore) +
  //                  ",HITS:" + String(stats.targetsHit) +
  //                  ",MULTIPLER:" + String(stats.highScore) + 
  //                  ",TIMELEFT:" + String(stas.timeleft);
  int fIdx = msg.indexOf("STATE:");
  int sIdx = msg.indexOf(",SCORE:");
  int tIdx = msg.indexOf(",HSCORE:");
  int foIdx = msg.indexOf(",HITS:");
  int fiIdx = msg.indexOf(",MULTIPLER:");
  int siIdx = msg.indexOf(",TIMELEFT:");

  if (fIdx != -1 && sIdx != -1 && tIdx != -1 && foIdx != -1 && fiIdx != -1) {
    boardData.state = msg.substring(fIdx + 6, sIdx);
    boardData.state.trim();
    // Serial.printf("%s\n", boardData.state);
    
    if (boardData.state == "STATE_ATTRACT")            boardData.bannerMsg = boardData.state + ": " + "INSERT PENNY TO START";
    else if (boardData.state == "STATE_LAUNCH_READY")      boardData.bannerMsg = boardData.state + ": " + "PLACE BALL IN PLUNGER";
    else if (boardData.state == "STATE_BALL_IN_PLUNGER") boardData.bannerMsg = boardData.state + ": " + "LAUNCH BALL";
    else if (boardData.state == "STATE_BALL_IN_PLAY")    boardData.bannerMsg = boardData.state + ": " + "USE FLIPPERS TO HOLD BALL IN PLAY FIELD";
    else if (boardData.state == "STATE_BALL_DRAINED")    boardData.bannerMsg = boardData.state + ": " + "OOPS BALL DRAINED";
    else if (boardData.state == "STATE_GAME_OVER")   boardData.bannerMsg = boardData.state + ": " + "GAME OVER!";

    boardData.currentScore = msg.substring(sIdx + 7, tIdx).toInt();
    // Serial.printf("%d\n", boardData.currentScore);

    boardData.highScore = msg.substring(tIdx + 8, foIdx).toInt();
    // Serial.printf("%d\n", boardData.highScore);

    boardData.bellHits = msg.substring(foIdx + 6, fiIdx).toInt();
    // Serial.printf("%d\n", boardData.bellHits);

    boardData.multiplier = msg.substring(fiIdx + 11, siIdx).toInt();
    // Serial.printf("%d\n", boardData.multiplier);

    boardData.timeLeft = msg.substring(siIdx + 10).toInt();
    // Serial.printf("%d\n", boardData.bellHits);
  }
}

// Helper to draw a clean bordered card with a top label
void drawCardBox(int x, int y, int w, int h, uint16_t borderColor, uint16_t bgColor, const String& label, uint16_t labelColor) {
  canvas.fillRoundRect(x, y, w, h, 8, bgColor);
  canvas.drawRoundRect(x, y, w, h, 8, borderColor);
  canvas.setTextDatum(top_center);
  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(labelColor);
  canvas.drawString(label, x + (w / 2), y + 6);
}

// ==========================================
// RENDER ALL 9 SECTIONS TO 800x480 CANVAS
// ==========================================
void drawScoreboard(const ScoreboardData& d) {
  canvas.fillScreen(TFT_BLACK);

  // Dynamic theme accent color based on active game state
  uint16_t accent = TFT_CYAN;
  if (d.state == "STATE_ATTRACT")            accent = TFT_MAGENTA;
  else if (d.state == "STATE_LAUNCH_READY")      accent = TFT_YELLOW;
  else if (d.state == "STATE_BALL_IN_PLUNGER") accent = TFT_GREEN;
  else if (d.state == "STATE_BALL_IN_PLAY")    accent = TFT_CYAN;
  else if (d.state == "STATE_BALL_DRAINED")    accent = TFT_BLUE;
  else if (d.state == "STATE_GAME_OVER")   accent = TFT_RED;

  uint16_t cardBg = 0x10A2; // Dark slate gray card background

  // ---------------------------------------------------------
  // ROW 1 (Y = 10..95): Player Name | Bonus/Mult | Time Left
  // ---------------------------------------------------------
  // Section 1: Player Name (X: 10..270, W: 260)
  drawCardBox(10, 10, 260, 85, accent, cardBg, "PLAYER", TFT_LIGHTGREY);
  canvas.setTextDatum(middle_center);
  canvas.setFont(&fonts::Font4);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString(d.playerName, 140, 62);

  // Section 2: Bonus / Multiplier (X: 276..524, W: 248)
  drawCardBox(276, 10, 248, 85, accent, cardBg, "MULTIPLIER / BONUS", TFT_LIGHTGREY);
  canvas.setFont(&fonts::Font4);
  canvas.setTextColor(TFT_CYAN);
  String bonusStr = String(d.multiplier) + "x  (+" + String(d.bonusPoints) + ")";
  canvas.drawString(bonusStr, 400, 62);

  // Section 3: Time Left (X: 530..790, W: 260)
  uint16_t timeColor = (d.timeLeft <= 10 && d.state == "STATE_BALL_IN_PLAY") ? TFT_RED : TFT_GREENYELLOW;
  drawCardBox(530, 10, 260, 85, accent, cardBg, "TIME LEFT", TFT_LIGHTGREY);
  canvas.setFont(&fonts::Font4);
  canvas.setTextColor(timeColor);
  canvas.drawString(String(d.timeLeft) + " SEC", 660, 62);

  // ---------------------------------------------------------
  // ROW 2 (Y = 101..265): Current Score (Full Width)
  // ---------------------------------------------------------
  // Section 4: Current Score (X: 10..790, W: 780, H: 164)
  drawCardBox(10, 101, 780, 164, accent, 0x0841, "CURRENT SCORE", accent);
  canvas.setTextDatum(middle_center);
  canvas.setFont(&fonts::Font8); // Large 75px arcade numeric font
  canvas.setTextColor(TFT_YELLOW);
  canvas.drawNumber(d.currentScore, 400, 195);

  // ---------------------------------------------------------
  // ROW 3 (Y = 271..355): Banner Message / Tips (Full Width)
  // ---------------------------------------------------------
  // Section 5: Banner Message (X: 10..790, W: 780, H: 84)
  drawCardBox(10, 271, 780, 84, TFT_ORANGE, 0x2104, "NEXT STEP / GAME TIP", TFT_ORANGE);
  canvas.setTextDatum(middle_center);
  canvas.setFont(&fonts::Font4);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString(d.bannerMsg, 400, 324);

  // ---------------------------------------------------------
  // ROW 4 (Y = 361..470): High Score | Bell | Bumper | Path
  // ---------------------------------------------------------
  // Section 6: Machine High Score (X: 10..200, W: 190)
  drawCardBox(10, 361, 190, 109, TFT_GOLD, cardBg, "HIGH SCORE", TFT_GOLD);
  canvas.setFont(&fonts::Font4);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawNumber(d.highScore, 105, 426);

  // Section 7: Bell Hits (X: 206..396, W: 190)
  drawCardBox(206, 361, 190, 109, TFT_SKYBLUE, cardBg, "BELL HITS", TFT_SKYBLUE);
  canvas.setFont(&fonts::Font4);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawNumber(d.bellHits, 301, 426);

  // Section 8: Bumper Hits (X: 402..592, W: 190)
  drawCardBox(402, 361, 190, 109, TFT_GREENYELLOW, cardBg, "BUMPER HITS", TFT_GREENYELLOW);
  canvas.setFont(&fonts::Font4);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawNumber(d.bumperHits, 497, 426);

  // Section 9: Path Hits (X: 598..790, W: 192)
  drawCardBox(598, 361, 192, 109, TFT_VIOLET, cardBg, "PATH HITS", TFT_VIOLET);
  canvas.setFont(&fonts::Font4);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawNumber(d.pathHits, 694, 426);

  // Push entire frame to IPS display at once (zero flicker)
  canvas.pushSprite(0, 0);
}

// ==========================================
// CROWPANEL ADVANCE 7.0" (800x480 IPS) CONFIG
// ==========================================
#define ADVANCE_I2C_SDA 15
#define ADVANCE_I2C_SCL 16

// Enable Backlight & Reset on CrowPanel Advance 7.0" (supports V1.0 & V1.2+ boards)
void initAdvanceBacklightAndReset() {

  // Prevent Wire from hanging forever on Core 4.x
  pinMode(ADVANCE_I2C_SDA, INPUT_PULLUP);
  pinMode(ADVANCE_I2C_SCL, INPUT_PULLUP);

  Wire.begin(ADVANCE_I2C_SDA, ADVANCE_I2C_SCL);
  Wire.setTimeOut(100); // 100ms timeout so it NEVER freezes
  
  Serial.println("Scanning I2C (SDA=15, SCL=16)...");
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("Found I2C device at 0x%02X\n", addr);
    }
  }

  // V1.2 / V1.3 / V1.4+ STC8H I2C controller at 0x30
  Wire.beginTransmission(0x30);
  Wire.write(0); // Max brightness
  uint8_t err = Wire.endTransmission();
  Serial.printf("I2C 0x30 backlight status: %d (0 = OK)\n", err);

  delay(500);

  // V1.0 TCA9534 IO Expander fallback (0x20 / 0x38)
  // Wire.beginTransmission(0x20);
  // Wire.write(0x03); // Configuration register
  // Wire.write(0x00); // All outputs
  // Wire.endTransmission();
  // Wire.beginTransmission(0x20);
  // Wire.write(0x01); // Output port register
  // Wire.write(0xFF); // Backlight ON & LCD Reset HIGH
  // Wire.endTransmission();
}

void init_wifi_udp_server() {
    // Start Standalone Wi-Fi Access Point (IP is always 192.168.4.1)
  //WiFi.softAP(apSSID, apPASS);
  WiFi.softAP("PinballDisplay");
  udp.begin(localPort);

  Serial.printf("Wifi Successful\n");
}

void read_data_over_udp() {
  int packetSize = udp.parsePacket();
  if (packetSize) {
    int len = udp.read(packetBuffer, sizeof(packetBuffer) - 1);
    if (len > 0) {
      packetBuffer[len] = '\0';
      parsePacket(String(packetBuffer));
    }
  }
}

void init_display(){
    // Initialize LCD regardless of I2C result
  Serial.println("Starting lcd.init()...");
  lcd.init();
  Serial.println("lcd.init() done! \n");

  lcd.setRotation(0); // 0 = Native 800x480 Landscape orientation
  lcd.fillScreen(TFT_BLUE);
  lcd.setTextColor(TFT_YELLOW, TFT_BLUE);
  lcd.setTextSize(4);
  lcd.setCursor(180, 210);
  lcd.print("PRESS START");
  Serial.printf("Initialized lcd \n");
}

void setup() {
  Serial.begin(115200); // UART0 connected to UNO R4 WiFi
  delay(500);

  Serial.printf("PSRAM size: %d bytes\n", ESP.getPsramSize());
  initAdvanceBacklightAndReset();

  init_display();
  delay(3000);

  init_wifi_udp_server();

  Serial.printf("prepare canvas\n");
  canvas.setPsram(true);        // <-- REQUIRED: allocates 768 KB sprite in PSRAM!
  canvas.setColorDepth(16);
  if (!canvas.createSprite(800, 480)) {
    Serial.println("ERROR: Failed to create 800x480 sprite!");
  } else {
    Serial.println("Sprite created successfully!");
  }

  drawScoreboard(boardData);
}

unsigned long lastUpdate = 0;

void loop() {
  // Throttle updates to ~20 FPS (every 50ms) so RGB DMA never starves
  if (millis() - lastUpdate >= 50) {
    lastUpdate = millis();

    read_data_over_udp();

    //boardData.currentScore = boardData.currentScore + 1;
    drawScoreboard(boardData);
  }
}
