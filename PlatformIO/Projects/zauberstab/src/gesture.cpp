// ============================================================================
//  gesture.cpp – Aufnahme + Klassifikation mit Edge Impulse
//
//  Das Modell erwartet genau das Format aus dem Training:
//  200 Samples × 6 Achsen (ax,ay,az,gx,gy,gz) hintereinander, 100 Hz.
// ============================================================================
#include <Arduino.h>
#include <codebyfabian-project-1_inferencing.h>
#include "gesture.h"
#include "imu.h"

// Sicherheitscheck beim Kompilieren: passt das Modell zu unserem Sensor-Code?
static_assert(EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME == 6, "Modell erwartet nicht 6 Achsen");
static_assert(EI_CLASSIFIER_INTERVAL_MS == 10, "Modell erwartet nicht 100 Hz");

// Eingabepuffer: 200 × 6 = 1200 Werte
static float buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];

GestureResult gestureCapture() {
  // --- 1) Aufnahme: alle 10 ms ein Sample, micros-basiert (kein delay) ---
  const uint32_t intervalUs = EI_CLASSIFIER_INTERVAL_MS * 1000;
  uint32_t next = micros();
  for (size_t i = 0; i < EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE;
       i += EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME) {
    while ((int32_t)(micros() - next) < 0) { /* warten bis zum nächsten Takt */ }
    next += intervalUs;
    readSample(&buffer[i]);   // schreibt ax,ay,az,gx,gy,gz direkt in den Puffer
  }

  // --- 2) Klassifikation ---
  signal_t signal;
  numpy::signal_from_buffer(buffer, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);

  ei_impulse_result_t result = {0};
  EI_IMPULSE_ERROR err = run_classifier(&signal, &result, false);
  if (err != EI_IMPULSE_OK) {
    Serial.printf("run_classifier Fehler: %d\n", (int)err);
    return {"nichts", 0.0f, false};
  }

  // --- 3) Ausgabe + beste Klasse suchen ---
  Serial.printf("Zeit: DSP %d ms, Klassifikation %d ms\n",
                result.timing.dsp, result.timing.classification);
  size_t best = 0;
  for (size_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
    Serial.printf("  %-10s %.3f\n", result.classification[i].label,
                  result.classification[i].value);
    if (result.classification[i].value > result.classification[best].value) best = i;
  }
  return {result.classification[best].label, result.classification[best].value, true};
}
