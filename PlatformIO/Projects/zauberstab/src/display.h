// ============================================================================
//  display.h – OLED SSD1306 128×64 (I²C, teilt sich D4/D5 mit dem MPU-6050)
//
//  Verkabelung: SDA -> D4, SCL -> D5, VCC -> 3V3, GND -> GND (Adresse 0x3C/0x3D)
//  Ohne angeschlossenes Display tun alle Funktionen einfach nichts.
// ============================================================================
#pragma once

// Erst NACH imuInit() aufrufen (dort wird der I²C-Bus gestartet).
bool displayInit();

// "Zauberstab" groß + eine Statuszeile, z. B. "Bereit"
void displayStatus(const char *status);

// Zauberspruch zur erkannten Geste anzeigen ("kreis" / "Peitsche")
void displaySpell(const char *label);
