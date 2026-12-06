// SPACE STRIKE for ESP32. Set your display and pins in config.h.
// Needs the Adafruit GFX, Adafruit ILI9341 and Adafruit ST7735/ST7789 libraries.

#include <Preferences.h>
#include "config.h"
#include "hardware.h"

Preferences prefs;

#include "space_strike.h"

void setup() {
  hardwareBegin();
  prefs.begin("spacestrike", false);
}

void loop() {
  strike::play();
}
