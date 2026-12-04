// ============================================================================
//  effects.h – LED-Effekte für den NeoPixel-Stick (8× WS2812B an D2)
//  Die Zauber-Animationen selbst stehen in spells.h (synchron zum Klang).
// ============================================================================
#pragma once

void effectsInit();        // Stick starten, Helligkeit begrenzen, alles aus
void ledsOff();            // alle LEDs aus

// Dauerzustände (bleiben an, bis ein anderer Effekt kommt)
void effectCalibrating();  // lila: "nicht bewegen", beim Start
void effectListening();    // blau: Geste wird gerade aufgenommen

// Kein Zauber erkannt
void effectNichts();       // 2× kurz gedimmt rot

// Für die Zauber-Animation: eine LED setzen (Farbe 0..1), dann anzeigen
void effectsSetPixel(int i, float r, float g, float b);
void effectsShow();
