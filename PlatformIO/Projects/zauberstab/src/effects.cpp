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

void effectKreis() {
  // Regenbogen über die 8 LEDs verteilen und weiterdrehen: 100 × 20 ms = 2 s
  for (int step = 0; step < 100; step++) {
    uint16_t offset = step * 1310;   // ~2 Umdrehungen des Farbkreises (65536)
    for (uint16_t i = 0; i < LED_COUNT; i++) {
      uint16_t hue = offset + i * (65536 / LED_COUNT);
      strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue)));
    }
    strip.show();
    delay(20);
  }
  ledsOff();
}

void effectPeitsche() {
  // Weiße Blitze
  for (int i = 0; i < 4; i++) {
    fillAll(255, 255, 255); delay(40);
    ledsOff();              delay(60);
  }
  // Gelb ausglühen: Helligkeit langsam herunterfahren
  for (int v = 255; v >= 0; v -= 5) {
    fillAll(v, v * 0.6, 0);  // gelb -> orange beim Abdunkeln
    delay(20);
  }
  ledsOff();
}

void effectNichts() {
  // 2× kurz gedimmt rot
  for (int i = 0; i < 2; i++) {
    fillAll(60, 0, 0); delay(150);
    ledsOff();         delay(150);
  }
}
