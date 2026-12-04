// ============================================================================
//  effects.cpp – LED-Effekte
//  Versorgung über den 5V-Pin (USB) -> Helligkeit auf 60/255 begrenzt.
// ============================================================================
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "effects.h"

static const uint8_t  LED_PIN        = D2;
static const uint16_t LED_COUNT      = 8;
static const uint8_t  MAX_BRIGHTNESS = 60;   // USB-Strombudget

static Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// Alle LEDs auf eine Farbe setzen und anzeigen
static void fillAll(uint8_t r, uint8_t g, uint8_t b) {
  strip.fill(strip.Color(r, g, b));
  strip.show();
}

void effectsInit() {
  strip.begin();
  strip.setBrightness(MAX_BRIGHTNESS);
  ledsOff();
}

void ledsOff() {
  strip.clear();
  strip.show();
}

void effectCalibrating() { fillAll(150, 0, 255); }  // lila
void effectListening()   { fillAll(0, 0, 255); }    // blau

void effectNichts() {
  // 2× kurz gedimmt rot
  for (int i = 0; i < 2; i++) {
    fillAll(60, 0, 0); delay(150);
    ledsOff();         delay(150);
  }
}

void effectsSetPixel(int i, float r, float g, float b) {
  strip.setPixelColor(i, 255 * constrain(r, 0.0f, 1.0f),
                         255 * constrain(g, 0.0f, 1.0f),
                         255 * constrain(b, 0.0f, 1.0f));
}

void effectsShow() { strip.show(); }
