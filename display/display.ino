
#define LGFX_USE_V1

#include <Wire.h>

#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
//#include <driver/i2c.h> //Wire.h already handles 

// =========================================================================
// 1. PASTE YOUR SPECIFIC CROWPANEL LGFX DISPLAY CONFIG HERE
// (Copy the LGFX class definition from Elecrow's wiki example for your
// exact screen size: 2.4", 2.8", 3.5", 4.3", 5.0", or 7.0")
// =========================================================================
class LGFX : public lgfx::LGFX_Device {
  // ... Your board's Panel & Bus config goes here ...
  
public:
  lgfx::Bus_RGB     _bus_instance;
  lgfx::Panel_RGB   _panel_instance;
  lgfx::Touch_GT911 _touch_instance;
  //Advance 7.0 use i2c for backlight
  LGFX(void) { /* Board-specific init from Elecrow template */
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

      // Blue data pins (B0 - B4)
      cfg.pin_d0  = GPIO_NUM_21; // B0
      cfg.pin_d1  = GPIO_NUM_47; // B1
      cfg.pin_d2  = GPIO_NUM_48; // B2
      cfg.pin_d3  = GPIO_NUM_45; // B3
      cfg.pin_d4  = GPIO_NUM_38; // B4

      // Green data pins (G0 - G5)
      cfg.pin_d5  = GPIO_NUM_9;  // G0
      cfg.pin_d6  = GPIO_NUM_10; // G1
      cfg.pin_d7  = GPIO_NUM_11; // G2
      cfg.pin_d8  = GPIO_NUM_12; // G3
      cfg.pin_d9  = GPIO_NUM_13; // G4
      cfg.pin_d10 = GPIO_NUM_14; // G5

      // Red data pins (R0 - R4)
      cfg.pin_d11 = GPIO_NUM_7;  // R0
      cfg.pin_d12 = GPIO_NUM_17; // R1
      cfg.pin_d13 = GPIO_NUM_18; // R2
      cfg.pin_d14 = GPIO_NUM_3;  // R3
      cfg.pin_d15 = GPIO_NUM_46; // R4

      // Sync & Clock pins (Advance 7.0" specific)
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

    {
      auto cfg = _touch_instance.config();
      cfg.x_min           = 0;
      cfg.x_max           = 800;
      cfg.y_min           = 0;
      cfg.y_max           = 480;
      cfg.pin_int         = -1;
      cfg.bus_shared      = true; //false; //// Shared with backlight controller (0x30) on GPIO 15/16
      cfg.offset_rotation = 0;
      cfg.i2c_port        = 0;//I2C_NUM_0;
      cfg.pin_sda         = GPIO_NUM_15;
      cfg.pin_scl         = GPIO_NUM_16;
      cfg.pin_rst         = -1;
      cfg.freq            = 400000;
      cfg.i2c_addr        = 0x5D; // 0x5D or 0x14
      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance);
    }

    setPanel(&_panel_instance);
  }
};

LGFX lcd;
LGFX_Sprite canvas(&lcd); // Off-screen buffer prevents score flicker

// =========================================================================
// 2. UART CONFIGURATION (Adjust RX/TX pins to match your CrowPanel model)
// =========================================================================
// Use GPIO 44 (RX) and GPIO 43 (TX) instead of 18/17 (which are LCD Red pins!)
#define RX_PIN 44
#define TX_PIN 43

// Pinball State Variables
unsigned long pinballScore = 0;
int pinballBall = 1;
int pinballMult = 1;
bool needsRedraw = true;

unsigned long lastBlinkTime = 0;
bool blinkState = true; // Toggles true/false for flashing text

// Change pinballState default to "IDLE"
String pinballState = "IDLE"; 

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("PSRAM size: %d bytes\n", ESP.getPsramSize());
  
  // Initialize UART1 to listen to the Arduino UNO R4 WiFi
  Serial1.begin(115200, SERIAL_8N1, RX_PIN, TX_PIN);

  // Wake STC8H1K28 backlight controller on I2C (SDA=15, SCL=16)
  pinMode(15, INPUT_PULLUP);
  pinMode(16, INPUT_PULLUP);

  // initialize I2C on the board's SDA/SCL pins (typically GPIO 15 & 16)
  Wire.begin(15, 16);
  Wire.setTimeOut(100); // 100ms timeout so it NEVER freezes

  Serial.println("Scanning I2C (SDA=15, SCL=16)...");
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("Found I2C device at 0x%02X\n", addr);
    }
  }

  Wire.beginTransmission(0x30);
  Wire.write(0); // 0 = Maximum brightness
  uint8_t err = Wire.endTransmission();
  Serial.printf("I2C 0x30 backlight status: %d (0 = OK)\n", err);

  // Initialize LCD regardless of I2C result
  Serial.println("Starting lcd.init()...");
  lcd.init();
  Serial.println("lcd.init() done!");
  lcd.setRotation(0); // 0 = Native 800x480 Landscape orientation
  lcd.fillScreen(TFT_BLUE);
  lcd.setTextColor(TFT_YELLOW, TFT_BLUE);
  lcd.setTextSize(4);
  lcd.setCursor(180, 210);
  lcd.print("PRESS START");
  Serial.printf("Initialized lcd");

  delay(3000);

  // Create full-screen sprite in PSRAM (or smaller sprite if no PSRAM)
  canvas.setPsram(true);
  canvas.createSprite(lcd.width(), lcd.height());
  
  drawDashboard();
}

void loop() {

    // 1. Non-blocking serial read from UNO R4 WiFi
  if (Serial1.available() > 0) {
    String packet = Serial1.readStringUntil('\n');
    packet.trim();
    if (packet.length() > 0) {
      parsePacket(packet);
      needsRedraw = true;
    }
  }

  // 2. Non-blocking flash timer (adjust speed per state)
  unsigned long blinkInterval = 500; // Default 500ms blink for IDLE
  if (pinballState == "PLAYING") {
    blinkInterval = 350;             // Slightly faster pulse while playing
  } else if (pinballState == "MULTIBALL!") {
    blinkInterval = 150;             // Rapid strobe during multiball
  }

  if (millis() - lastBlinkTime >= blinkInterval) {
    lastBlinkTime = millis();
    blinkState = !blinkState;

    // Only trigger a screen redraw for states that actually flash
    if (pinballState == "IDLE" || pinballState == "PLAYING" || pinballState == "MULTIBALL!") {
      needsRedraw = true;
    }
  }

  // 3. Render frame only when data changes or blink flips
  if (needsRedraw) {
    drawDashboard();
    needsRedraw = false;
  }
}

void parsePacket(String data) {
  // Expected format: STATE,SCORE,BALL,MULTIPLIER
  int idx1 = data.indexOf(',');
  int idx2 = data.indexOf(',', idx1 + 1);
  int idx3 = data.indexOf(',', idx2 + 1);

  if (idx1 > 0 && idx2 > idx1 && idx3 > idx2) {
    pinballState = data.substring(0, idx1);
    pinballScore = strtoul(data.substring(idx1 + 1, idx2).c_str(), NULL, 10);
    pinballBall  = data.substring(idx2 + 1, idx3).toInt();
    pinballMult  = data.substring(idx3 + 1).toInt();
  }
}

String formatWithCommas(unsigned long val) {
  String s = String(val);
  int len = s.length();
  for (int i = len - 3; i > 0; i -= 3) {
    s = s.substring(0, i) + "," + s.substring(i);
  }
  return s;
}

void drawDashboardold() {
  int w = canvas.width();
  int h = canvas.height();

  canvas.fillScreen(0x0841); // Dark navy background

  // Top Header Bar (Game State)
  uint16_t bannerColor = TFT_BLUE;
  if (pinballState == "MULTIBALL!") bannerColor = TFT_ORANGE;
  else if (pinballState == "TILT" || pinballState == "GAME_OVER") bannerColor = TFT_RED;
  else if (pinballState == "PLAYING") bannerColor = 0x03E0; // Dark Green

  canvas.fillRect(0, 0, w, h * 0.22, bannerColor);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(3);
  canvas.drawString(pinballState, w / 2, (h * 0.22) / 2);

  // Center Score Display
  canvas.setTextColor(TFT_YELLOW);
  canvas.setTextSize(w >= 800 ? 6 : 4);
  canvas.drawString(formatWithCommas(pinballScore), w / 2, h * 0.52);

  // Bottom Status Bar (Ball & Multiplier)
  canvas.drawFastHLine(10, h * 0.78, w - 20, TFT_DARKGREY);
  canvas.setTextSize(2);
  
  canvas.setTextDatum(ML_DATUM);
  canvas.setTextColor(TFT_CYAN);
  canvas.drawString("BALL: " + String(pinballBall), 20, h * 0.89);

  canvas.setTextDatum(MR_DATUM);
  canvas.setTextColor(TFT_MAGENTA);
  canvas.drawString("BONUS: " + String(pinballMult) + "X", w - 20, h * 0.89);

  // Push complete frame to screen at once
  canvas.pushSprite(0, 0);
}

void drawDashboard() {
  int w = canvas.width();
  int h = canvas.height();

  canvas.fillScreen(0x0841); // Dark navy background

  // --- TOP BANNER (State Header) ---
  uint16_t bannerColor = TFT_BLUE;
  if (pinballState == "MULTIBALL!") bannerColor = TFT_ORANGE;
  else if (pinballState == "TILT" || pinballState == "GAME_OVER") bannerColor = TFT_RED;
  else if (pinballState == "PLAYING") bannerColor = 0x03E0; // Dark Green

  canvas.fillRect(0, 0, w, h * 0.22, bannerColor);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(3);

  // Flash the top banner text during PLAYING or MULTIBALL!
  if (pinballState == "PLAYING" || pinballState == "MULTIBALL!") {
    if (blinkState) {
      canvas.drawString(pinballState, w / 2, (h * 0.22) / 2);
    }
  } else {
    canvas.drawString(pinballState, w / 2, (h * 0.22) / 2);
  }

  // --- CENTER DISPLAY (Attract Prompt vs. Active Score) ---
  if (pinballState == "IDLE") {
    // Flashing "PRESS START" attract message
    if (blinkState) {
      canvas.setTextColor(TFT_YELLOW);
      canvas.setTextSize(w >= 800 ? 5 : 3);
      canvas.drawString("PRESS START", w / 2, h * 0.45);
    }
    // Show previous/high score steadily below the flashing prompt
    canvas.setTextColor(TFT_LIGHTGREY);
    canvas.setTextSize(2);
    canvas.drawString("LAST SCORE: " + formatWithCommas(pinballScore), w / 2, h * 0.65);

  } else {
    // Active Gameplay Score (steady so it stays easy to read)
    canvas.setTextColor(TFT_YELLOW);
    canvas.setTextSize(w >= 800 ? 6 : 4);
    canvas.drawString(formatWithCommas(pinballScore), w / 2, h * 0.52);
  }

  // --- BOTTOM STATUS BAR ---
  canvas.drawFastHLine(10, h * 0.78, w - 20, TFT_DARKGREY);
  canvas.setTextSize(2);

  if (pinballState == "IDLE") {
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(TFT_CYAN);
    canvas.drawString("FREE PLAY", w / 2, h * 0.89);
  } else {
    canvas.setTextDatum(ML_DATUM);
    canvas.setTextColor(TFT_CYAN);
    canvas.drawString("BALL: " + String(pinballBall), 20, h * 0.89);

    canvas.setTextDatum(MR_DATUM);
    canvas.setTextColor(TFT_MAGENTA);
    canvas.drawString("BONUS: " + String(pinballMult) + "X", w - 20, h * 0.89);
  }

  // Push complete sprite frame to screen with zero flicker
  canvas.pushSprite(0, 0);
}

