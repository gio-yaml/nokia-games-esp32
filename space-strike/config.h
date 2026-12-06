#pragma once

// Your display: leave exactly one uncommented.
#define DISPLAY_ILI9341_240x320
// #define DISPLAY_ILI9341_320x240
// #define DISPLAY_ST7789_240x320
// #define DISPLAY_ST7789_240x240
// #define DISPLAY_ST7789_170x320
// #define DISPLAY_ST7735_128x160

#define TFT_SCK    18
#define TFT_MOSI   23
#define TFT_CS      5
#define TFT_DC      2
#define TFT_RST     4   // -1 if RESET is tied to EN/3V3

#define TFT_SPI_HZ 40000000   // drop to 20000000 if you get noise with long wires
#define TFT_MADCTL -1         // clone panels with a mirrored image or swapped colors: try 0x20, 0x48 or 0x88

// Buttons: one leg on the GPIO, the other on GND. Avoid GPIO 34-39 on the classic ESP32 (no pull-up).
#define PIN_UP     32
#define PIN_DOWN   33
#define PIN_LEFT   25
#define PIN_RIGHT  26
#define PIN_A      27
#define PIN_B      13
#define PIN_START  14

#define PIN_BUZZER -1   // passive buzzer pin, or -1 for silence
