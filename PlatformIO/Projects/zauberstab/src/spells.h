// ============================================================================
//  spells.h – Klang und Licht der Zaubersprüche
//  (übernommen aus dem Branch esp32s3-hardware-test, angepasst an den C6)
//
//  sound(): ein Audio-Sample (-1..1) zum Zeitpunkt t
//  light(): Farbe einer LED zum Zeitpunkt t
//
//  C6-Anpassung: Der ESP32-C6 hat keine Gleitkomma-Hardware (FPU), Floats
//  werden in Software gerechnet. Darum 16 kHz statt 44,1 kHz Abtastrate,
//  sonst kommt die Klangerzeugung nicht in Echtzeit hinterher.
//  Lumos entfällt: dafür gibt es (noch) keine Klasse im Modell.
// ============================================================================
#pragma once
#include <math.h>
#include <stdint.h>

constexpr uint32_t SAMPLE_RATE = 16000;
constexpr int NUM_PIXELS = 8;

struct Rgb {
  float r, g, b;  // 0..1
};

// Klangerzeuger; wird vor jedem Zauber neu angelegt.
struct Synth {
  float phase[NUM_PIXELS + 1] = {};
  uint32_t seed = 1;
  float smooth = 0;

  // Sinus (schnelle Näherung), eine Stimme pro Index
  float sine(int voice, float freq) {
    float &p = phase[voice];
    p += freq * (1.0f / SAMPLE_RATE);
    if (p >= 0.5f) p -= 1;
    const float y = 8 * p - 16 * p * fabsf(p);
    return 0.775f * y + 0.225f * y * fabsf(y);
  }

  // Weißes Rauschen
  float noise() {
    seed = seed * 1664525 + 1013904223;
    return (int32_t)seed / 2147483648.0f;
  }

  // Rauschen ohne scharfe Höhen, klingt wie Wind
  float wind() {
    smooth += 0.12f * (noise() - smooth);
    return smooth * 3;
  }
};

struct Spell {
  const char *name;
  float seconds;
  float (*sound)(Synth &synth, float t);
  Rgb (*light)(int pixel, float t);
};

// --- Incarcerus (Geste "Peitsche"): fesselt mit magischen Seilen.
//     Klang: Hahn spannen, dann SCHUSS beim weißen Blitz.
//     Licht: goldenes Seil kreist, dann weißer Blitz ---
constexpr float CRACK = 0.95f;  // Sekunden bis zum Schuss (= weißer LED-Blitz)

inline float incarcerusTurns(float t) { return 4 * t + 4 * t * t; }

inline float incarcerusSound(Synth &s, float t) {
  if (t < CRACK) {
    // Zwei kurze metallische Klicks (Hahn spannen), sonst Stille
    for (float click : {0.30f, 0.42f}) {
      const float dt = t - click;
      if (dt >= 0 && dt < 0.01f) return 0.5f * s.noise() * expf(-300 * dt);
    }
    return 0;
  }
  const float d = t - CRACK;
  const float knall  = s.noise() * expf(-60 * d);                    // scharfer Knall
  const float wumms  = s.sine(1, 50 + 100 * expf(-20 * d)) * expf(-8 * d);  // tiefer Druck
  const float grollen = s.wind() * expf(-6 * d);                     // Nachhall
  return 0.7f * knall + 0.8f * wumms + 0.3f * grollen;
}

inline Rgb incarcerusLight(int pixel, float t) {
  if (t >= CRACK) {  // weißer Blitz, glüht orange aus
    const float d = t - CRACK;
    const float glow = expf(-4 * d), white = expf(-14 * d);
    return {glow, 0.4f * glow + 0.6f * white, white};
  }
  // Goldener Komet mit Schweif
  float behind = incarcerusTurns(t) - (float)pixel / NUM_PIXELS;
  behind -= floorf(behind);
  const float glow = expf(-6 * behind);
  return {glow, 0.5f * glow, 0};
}

// --- Wingardium Leviosa (Geste "kreis"): schwebende Glocken, jede Note
//     lässt die nächste LED aufleuchten ---
constexpr float NOTE_GAP = 0.2f;  // Sekunden zwischen den Noten

inline float leviosaSound(Synth &s, float t) {
  static constexpr float NOTES[NUM_PIXELS] = {587.33f,  739.99f,  880.00f,  987.77f,
                                              1174.66f, 1479.98f, 1760.00f, 2349.32f};
  float sum = 0;
  for (int i = 0; i < NUM_PIXELS; i++) {
    const float d = t - i * NOTE_GAP;
    if (d < 0) break;
    // Klingt aus wie eine Glocke (ohne expf, das wäre für 8 Noten zu langsam)
    float fade = 1 - 0.6f * d;
    if (fade <= 0) continue;
    fade *= fade;
    fade *= fade;
    const float attack = d < 0.005f ? d * 200 : 1;
    sum += s.sine(i, NOTES[i]) * attack * fade;
  }
  const float vibrato = 1 + 0.01f * sinf(2 * (float)M_PI * 5 * t);
  const float pad = s.sine(NUM_PIXELS, (293.66f + 105 * t) * vibrato);
  return 0.35f * sum + 0.12f * pad;
}

inline Rgb leviosaLight(int pixel, float t) {
  const float d = t - pixel * NOTE_GAP;
  if (d < 0) return {0, 0, 0};
  const float glow = expf(-1.2f * d) * (0.7f + 0.3f * sinf(12 * t + 2 * pixel));
  const float x = (float)pixel / (NUM_PIXELS - 1);  // lila -> cyan
  return {0.7f * (1 - x) * glow, 0.7f * x * glow, glow};
}

constexpr Spell INCARCERUS = {"Incarcerus", 1.8f, incarcerusSound, incarcerusLight};
constexpr Spell LEVIOSA = {"Wingardium Leviosa", 2.8f, leviosaSound, leviosaLight};
