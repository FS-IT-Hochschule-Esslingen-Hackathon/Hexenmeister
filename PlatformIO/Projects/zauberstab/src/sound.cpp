// ============================================================================
//  sound.cpp – Klang über I²S, LEDs im gleichen Takt (alle 10 ms)
// ============================================================================
#include <Arduino.h>
#include <ESP_I2S.h>
#include "sound.h"
#include "effects.h"

static const int PIN_BCLK = D9;   // Bit-Takt
static const int PIN_LRC  = D8;   // Links/Rechts-Takt (Word Select)
static const int PIN_DIN  = D10;  // Audiodaten

static const float VOLUME = 0.3f;  // 0.0 … 1.0

static I2SClass i2s;
static bool audioOk = false;

bool soundInit() {
  i2s.setPins(PIN_BCLK, PIN_LRC, PIN_DIN);
  audioOk = i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT,
                      I2S_SLOT_MODE_STEREO);
  Serial.printf("Audio: %s\n", audioOk ? "ok" : "FEHLER");
  return audioOk;
}

void playSpell(const Spell &spell) {
  constexpr size_t FRAMES = SAMPLE_RATE / 100;  // 10 ms Klang pro Schritt
  static int16_t buf[FRAMES * 2];               // links + rechts
  const uint32_t total = spell.seconds * SAMPLE_RATE;
  const uint32_t start = millis();
  Synth synth;

  for (uint32_t pos = 0; pos < total;) {
    // 1) LEDs für diesen Zeitpunkt setzen
    const float time = (float)pos / SAMPLE_RATE;
    for (int i = 0; i < NUM_PIXELS; i++) {
      const Rgb c = spell.light(i, time);
      effectsSetPixel(i, c.r, c.g, c.b);
    }
    effectsShow();

    // 2) 10 ms Klang berechnen (die letzten 100 ms ausblenden)
    for (size_t i = 0; i < FRAMES; i++, pos++) {
      const float left = total > pos ? (float)(total - pos) / SAMPLE_RATE : 0;
      const float fade = min(left / 0.1f, 1.0f);
      const float sample = spell.sound(synth, (float)pos / SAMPLE_RATE) * fade;
      buf[2 * i] = buf[2 * i + 1] = constrain(sample, -1.0f, 1.0f) * VOLUME * 32767;
    }

    // 3) An den Verstärker schicken. write() wartet, bis Platz im Puffer ist,
    //    und gibt so den Takt vor. Ohne Audio: einfach 10 ms warten.
    if (audioOk) {
      audioOk = i2s.write((uint8_t *)buf, sizeof(buf)) == sizeof(buf);
    } else {
      delay(10);
    }
  }
  ledsOff();

  // Dauert es deutlich länger als spell.seconds, ist der C6 zu langsam
  // -> SAMPLE_RATE in spells.h weiter senken (z. B. 11025).
  Serial.printf("Zauber: %s (%lu ms, soll %d ms, Audio %s)\n", spell.name,
                millis() - start, (int)(spell.seconds * 1000), audioOk ? "ok" : "FEHLER");
}
