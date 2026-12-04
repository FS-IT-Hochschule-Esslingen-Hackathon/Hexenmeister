// ============================================================================
//  effects.h – LED-Effekte für den NeoPixel-Stick (8× WS2812B an D2)
// ============================================================================
#pragma once

void effectsInit();        // Stick starten, Helligkeit begrenzen, alles aus
void ledsOff();            // alle LEDs aus

// Dauerzustände (bleiben an, bis ein anderer Effekt kommt)
void effectCalibrating();  // lila: "nicht bewegen", beim Start
void effectListening();    // blau: Geste wird gerade aufgenommen

// Ergebnis-Effekte (laufen ab und schalten danach aus)
void effectKreis();        // rotierender Regenbogen, ~2 s
void effectPeitsche();     // weiße Blitze, dann gelb ausglühend
void effectNichts();       // 2× kurz gedimmt rot
