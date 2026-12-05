// ============================================================================
//  ZAUBERSTAB – Hauptprogramm
//
//  Zwei Varianten, per Build-Flag aus platformio.ini gewählt:
//    APP_STREAM  (pio run -e stream): Sensordaten mit 100 Hz ausgeben,
//                zum Datensammeln für Edge Impulse
//    APP_WAND    (pio run -e wand):   finale Zauberstab-Firmware
// ============================================================================
#include <Arduino.h>
#include "imu.h"

#if defined(APP_STREAM)
// ---------------------------------------------------------------------------
//  STREAM: Datenaufnahme
// ---------------------------------------------------------------------------
#define PLOT 0   // 1 = Teleplot-Graph, 0 = CSV für Edge Impulse Data Forwarder

void setup() {
  Serial.begin(115200);
  delay(2000);        // Zeit, um den Serial Monitor zu öffnen
  imuInit();
  imuCalibrate();     // Stab still halten!
}

void loop() {
  // Alle 10 ms (= 100 Hz) einen Messwert. "next" wird aufaddiert,
  // damit sich kleine Verzögerungen nicht aufsummieren.
  static uint32_t next = micros();
  if ((int32_t)(micros() - next) < 0) return;
  next += 10000;

  float s[6];
  readSample(s);

#if PLOT
  Serial.printf(">ax:%.3f\n>ay:%.3f\n>az:%.3f\n>gx:%.2f\n>gy:%.2f\n>gz:%.2f\n",
                s[0], s[1], s[2], s[3], s[4], s[5]);
#else
  Serial.printf("%.3f,%.3f,%.3f,%.2f,%.2f,%.2f\n", s[0], s[1], s[2], s[3], s[4], s[5]);
#endif
}

#elif defined(APP_WAND)
// ---------------------------------------------------------------------------
//  WAND: Taster drücken -> 2 s Geste (blau) -> Modell -> Zauber
//         (Sound + LED-Animation + Text auf dem OLED)
//  Fallback ohne Taster: Taste 'g' im Serial Monitor (mit Countdown)
// ---------------------------------------------------------------------------
#include <string.h>
#include "gesture.h"
#include "effects.h"
#include "sound.h"
#include "display.h"

static const uint8_t  BUTTON_PIN  = D1;    // Taster gegen GND
static const uint32_t DEBOUNCE_MS = 30;    // Entprellzeit
static const float    MIN_CONFIDENCE = 0.6f;

// Liefert true, wenn der Taster (entprellt) gedrückt bzw. losgelassen ist:
// Der Pegel muss DEBOUNCE_MS lang stabil sein.
static bool buttonStable(int level) {
  uint32_t start = millis();
  while (millis() - start < DEBOUNCE_MS) {
    if (digitalRead(BUTTON_PIN) != level) return false;
  }
  return true;
}

// Eine Geste aufnehmen, erkennen und den passenden Zauber auslösen
static void castSpell() {
  displayStatus("Zaubere ...!");
  effectListening();                       // blau = ich höre zu
  GestureResult r = gestureCapture();
  Serial.printf("=> %s (%.0f %%)\n\n", r.label, r.confidence * 100);

  // Unsicher oder "nichts" -> kein Zauber
  if (!r.ok || r.confidence < MIN_CONFIDENCE || strcmp(r.label, "nichts") == 0) {
    displaySpell("nichts");
    effectNichts();
  } else if (strcmp(r.label, "kreis") == 0) {
    displaySpell(r.label);
    playVoiceLeviosa();                    // Stimme: "Wingardium Leviosa!"
    playSpell(LEVIOSA);                    // danach Glocken + LED-Animation
  } else if (strcmp(r.label, "Peitsche") == 0) {
    displaySpell(r.label);
    playSpell(INCARCERUS);                 // Peitsche -> Incarcerus mit Schuss
  } else {
    effectNichts();                        // unbekanntes Label
  }
  ledsOff();
  displayStatus("Bereit");
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);       // nicht gedrückt = HIGH
  effectsInit();
  effectCalibrating();                     // lila = nicht bewegen
  delay(2000);                             // Zeit für den Serial Monitor
  imuInit();                               // startet auch den I²C-Bus
  displayInit();                           // OLED hängt am selben Bus
  soundInit();
  displayStatus("Bitte still halten");
  Serial.println("Kalibriere – Stab nicht bewegen ...");
  imuCalibrate();
  ledsOff();
  displayStatus("Bereit");
  Serial.println("Bereit – Taster drücken (oder 'g' im Serial Monitor).");
}

void loop() {
  // 1) Taster: Druck startet sofort die Aufnahme
  if (digitalRead(BUTTON_PIN) == LOW && buttonStable(LOW)) {
    Serial.println("Taster – LOS! (2 s)");
    castSpell();
    // Erst weitermachen, wenn der Taster losgelassen wurde
    while (!(digitalRead(BUTTON_PIN) == HIGH && buttonStable(HIGH))) { delay(5); }
    return;
  }

  // 2) Fallback: 'g' im Serial Monitor, mit Countdown
  if (Serial.available() && Serial.read() == 'g') {
    for (int i = 3; i > 0; i--) { Serial.printf("%d ...\n", i); delay(1000); }
    Serial.println("LOS! (2 s)");
    castSpell();
  }
}

#else
#error "Bitte APP_STREAM oder APP_WAND per Build-Flag setzen (pio run -e stream / -e wand)"
#endif
