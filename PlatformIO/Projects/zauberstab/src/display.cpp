// ============================================================================
//  display.cpp – Texte und Bilder auf dem OLED
//  (übernommen aus dem Branch esp32s3-hardware-test)
// ============================================================================
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <string.h>
#include "display.h"

// -1 = kein Reset-Pin; I²C-Takt 400 kHz wie beim Sensor
static Adafruit_SSD1306 display(128, 64, &Wire, -1, 400000, 400000);
static uint8_t oledAddress = 0;  // 0 = kein Display gefunden

static bool i2cDeviceAt(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

// Text zentriert ausgeben; Größe 1 = 6×8 Pixel pro Zeichen
static void printCentered(const char *text, int y, int size) {
  display.setTextSize(size);
  display.setCursor((128 - (int)strlen(text) * 6 * size) / 2, y);
  display.print(text);
}

// Bildschirm leeren. false, wenn kein Display da ist.
static bool startScreen() {
  if (!oledAddress) return false;
  display.cp437(true);   // richtiger Zeichensatz: \x84 = ä
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  return true;
}

bool displayInit() {
  for (uint8_t address : {0x3C, 0x3D}) {
    // display.begin() allein meldet auch ohne Display Erfolg -> erst anpingen.
    // Letztes "false": Wire NICHT neu starten, das hat imuInit() schon getan.
    if (!oledAddress && i2cDeviceAt(address) &&
        display.begin(SSD1306_SWITCHCAPVCC, address, true, false)) {
      oledAddress = address;
    }
  }
  Serial.printf("OLED: %s\n", oledAddress ? "ok" : "nicht gefunden");
  return oledAddress != 0;
}

void displayStatus(const char *status) {
  if (!startScreen()) return;
  printCentered("Zauberstab", 14, 2);
  printCentered(status, 42, 1);
  display.display();
}

void displaySpell(const char *label) {
  if (!startScreen()) return;
  if (strcmp(label, "Peitsche") == 0) {
    // Incarcerus: Spruch + Wirkung, unten ein Seil mit Schlinge
    printCentered("INCARCERUS", 0, 2);
    printCentered("Fesselt den Gegner", 20, 1);
    printCentered("mit magischen Seilen", 30, 1);
    display.drawLine(0, 62, 70, 52, SSD1306_WHITE);            // Seil
    display.drawRoundRect(70, 42, 56, 20, 10, SSD1306_WHITE);  // Schlinge
    display.drawRoundRect(71, 43, 54, 18, 9, SSD1306_WHITE);
  } else if (strcmp(label, "kreis") == 0) {
    // Wingardium Leviosa: Spruch + Wirkung
    printCentered("Wingardium", 0, 2);
    printCentered("Leviosa", 18, 2);
    printCentered("L\x84sst Dinge", 42, 1);
    printCentered("schweben", 52, 1);
  } else {
    printCentered("...nichts", 20, 2);
  }
  display.display();
}
