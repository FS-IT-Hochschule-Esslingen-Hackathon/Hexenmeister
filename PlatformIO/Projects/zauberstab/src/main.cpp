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
//  WAND: Geste erkennen (Auslösen vorerst per Taste 'g' im Serial Monitor)
// ---------------------------------------------------------------------------
#include "gesture.h"

void setup() {
  Serial.begin(115200);
  delay(2000);
  imuInit();
  Serial.println("Kalibriere – Stab nicht bewegen ...");
  imuCalibrate();
  Serial.println("Bereit – 'g' im Serial Monitor drücken.");
}

void loop() {
  if (!Serial.available()) return;
  if (Serial.read() != 'g') return;

  // Countdown, damit man den Stab in die Hand nehmen kann
  for (int i = 3; i > 0; i--) { Serial.printf("%d ...\n", i); delay(1000); }
  Serial.println("LOS! (2 s)");

  GestureResult r = gestureCapture();
  Serial.printf("=> %s (%.0f %%)\n\n", r.label, r.confidence * 100);
}

#else
#error "Bitte APP_STREAM oder APP_WAND per Build-Flag setzen (pio run -e stream / -e wand)"
#endif
