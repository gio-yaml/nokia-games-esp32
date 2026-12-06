// BOUNCY BALL for ESP32. Set your display and pins in config.h.
// Needs the Adafruit GFX, Adafruit ILI9341 and Adafruit ST7735/ST7789 libraries.

#include <Preferences.h>
#include "config.h"
#include "hardware.h"

Preferences prefs;

#include "bouncy_ball.h"

void setup() {
  hardwareBegin();
  prefs.begin("bouncyball", false);
}

void loop() {
  bouncy::play();
}
