#pragma once
#include <SPI.h>
#include <Adafruit_GFX.h>

#if defined(DISPLAY_ILI9341_240x320) || defined(DISPLAY_ILI9341_320x240)
  #include <Adafruit_ILI9341.h>
  Adafruit_ILI9341 tft(&SPI, TFT_DC, TFT_CS, TFT_RST);
  #ifdef DISPLAY_ILI9341_240x320
    const int SCREEN_W = 240, SCREEN_H = 320;
  #else
    const int SCREEN_W = 320, SCREEN_H = 240;
  #endif
#elif defined(DISPLAY_ST7789_240x320) || defined(DISPLAY_ST7789_240x240) || defined(DISPLAY_ST7789_170x320)
  #include <Adafruit_ST7789.h>
  #define USE_ST7789
  Adafruit_ST7789 tft(&SPI, TFT_CS, TFT_DC, TFT_RST);
  #if defined(DISPLAY_ST7789_240x320)
    const int SCREEN_W = 240, SCREEN_H = 320;
  #elif defined(DISPLAY_ST7789_240x240)
    const int SCREEN_W = 240, SCREEN_H = 240;
  #else
    const int SCREEN_W = 170, SCREEN_H = 320;
  #endif
#elif defined(DISPLAY_ST7735_128x160)
  #include <Adafruit_ST7735.h>
  #define USE_ST7735
  Adafruit_ST7735 tft(&SPI, TFT_CS, TFT_DC, TFT_RST);
  const int SCREEN_W = 128, SCREEN_H = 160;
#else
  #error "Pick your display in config.h"
#endif

enum { BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_A, BTN_B, BTN_START, BTN_COUNT };

#ifndef PIN_B
#define PIN_B -1
#endif

const int BUTTON_PINS[BTN_COUNT] = {PIN_UP, PIN_DOWN, PIN_LEFT, PIN_RIGHT, PIN_A, PIN_B, PIN_START};
volatile uint16_t heldMask;
volatile uint32_t pressCount[BTN_COUNT];
uint32_t seenCount[BTN_COUNT];

void buttonTask(void *) {
  bool down[BTN_COUNT] = {};
  uint8_t stable[BTN_COUNT] = {};
  for (;;) {
    uint16_t mask = 0;
    for (int i = 0; i < BTN_COUNT; i++) {
      if (BUTTON_PINS[i] < 0) continue;
      bool now = digitalRead(BUTTON_PINS[i]) == LOW;
      if (now != down[i]) {
        if (++stable[i] >= 3) { stable[i] = 0; down[i] = now; if (now) pressCount[i]++; }
      } else stable[i] = 0;
      if (down[i]) mask |= 1 << i;
    }
    heldMask = mask;
    vTaskDelay(pdMS_TO_TICKS(4));
  }
}

bool btnHeld(int b) { return heldMask & (1 << b); }

bool btnPressed(int b) {
  uint32_t c = pressCount[b];
  if (c == seenCount[b]) return false;
  seenCount[b] = c;
  return true;
}

void btnClear() { for (int i = 0; i < BTN_COUNT; i++) seenCount[i] = pressCount[i]; }

void sound(int freq, int ms) {
#if PIN_BUZZER >= 0
  tone(PIN_BUZZER, freq, ms);
#endif
}

void hardwareBegin() {
  for (int p : BUTTON_PINS) if (p >= 0) pinMode(p, INPUT_PULLUP);
  xTaskCreate(buttonTask, "buttons", 2048, nullptr, 2, nullptr);

  SPI.begin(TFT_SCK, -1, TFT_MOSI, TFT_CS);
  delay(300);  // some panels wake up slower than the ESP32
#if defined(USE_ST7789)
  tft.init(SCREEN_W, SCREEN_H);
  tft.setSPISpeed(TFT_SPI_HZ);
  tft.setRotation(0);
#elif defined(USE_ST7735)
  tft.initR(INITR_BLACKTAB);
  tft.setSPISpeed(TFT_SPI_HZ);
  tft.setRotation(0);
#else
  tft.begin(TFT_SPI_HZ);
  tft.setRotation(SCREEN_W > SCREEN_H ? 1 : 0);
#endif
#if TFT_MADCTL >= 0
  uint8_t m = TFT_MADCTL;
  tft.sendCommand(0x36, &m, 1);
#endif
}
