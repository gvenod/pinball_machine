#define LGFX_USE_V1
#include <Wire.h>
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>

class LGFX : public lgfx::LGFX_Device {
public:
  lgfx::Bus_RGB   _bus_instance;
  lgfx::Panel_RGB _panel_instance;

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

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("PSRAM size: %d bytes\n", ESP.getPsramSize());

  // Prevent Wire from hanging forever on Core 4.x
  pinMode(15, INPUT_PULLUP);
  pinMode(16, INPUT_PULLUP);
  // 1. Wake STC8H1K28 backlight controller on v1.5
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
  Wire.write(0); // Max brightness
  uint8_t err = Wire.endTransmission();
  Serial.printf("I2C 0x30 backlight status: %d (0 = OK)\n", err);

  delay(500);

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
}

void loop() {}