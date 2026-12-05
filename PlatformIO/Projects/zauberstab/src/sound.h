// ============================================================================
//  sound.h – Lautsprecher (MAX98357A über I²S) + Zauber abspielen
//
//  Verkabelung MAX98357A -> XIAO ESP32-C6:
//    LRC -> D8,  BCLK -> D9,  DIN -> D10,  VIN -> 5V,  GND -> GND
// ============================================================================
#pragma once
#include "spells.h"

// I²S starten. false = Fehler (Zauber laufen dann ohne Ton weiter).
bool soundInit();

// Stimme "Wingardium Leviosa" (aus voice_leviosa.h), LEDs pulsieren lila
void playVoiceLeviosa();

// Spielt Klang + LED-Animation eines Zaubers synchron ab, danach LEDs aus.
void playSpell(const Spell &spell);
