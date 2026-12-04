// ============================================================================
//  gesture.h – Geste aufnehmen und mit dem Edge-Impulse-Modell erkennen
// ============================================================================
#pragma once

struct GestureResult {
  const char* label;     // "kreis", "nichts" oder "Peitsche" (case-sensitive!)
  float confidence;      // 0.0 … 1.0
  bool ok;               // false, wenn die Klassifikation fehlgeschlagen ist
};

// Nimmt 2 s (200 Samples à 10 ms) auf, klassifiziert und gibt die beste
// Klasse zurück. Alle Wahrscheinlichkeiten + Zeiten gehen auf Serial.
GestureResult gestureCapture();
