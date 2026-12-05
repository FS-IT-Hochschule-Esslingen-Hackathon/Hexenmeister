// Zauberstab: XIAO ESP32S3 + MPU-6050 + MAX98357A-Lautsprecher + SSD1306-OLED + NeoPixels
//   schnell nach unten ziehen       -> Lasso
//   Kreis zeichnen                  -> Wingardium Leviosa
//   zweimal links/rechts schwingen  -> Lumos
// Ohne Geste bleibt der Stab still und dunkel.
// Ist kein Bewegungssensor angeschlossen, zeigt er nach dem Start jeden Zauber einmal.
#include <Adafruit_GFX.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <ESP_I2S.h>
#include <Wire.h>

#include "gestures.h"
#include "spells.h"

// D-Bezeichnungen verwenden: Die GPIO-Nummern unterscheiden sich je nach XIAO-Board.
constexpr int PIN_BCLK = D2;
constexpr int PIN_LRC = D3;
constexpr int PIN_DIN = D10;
constexpr int PIN_SDA = D4;  // OLED und Bewegungssensor teilen sich diese zwei Pins
constexpr int PIN_SCL = D5;
constexpr int PIN_PIXEL = D0;

constexpr uint8_t BRIGHTNESS = 80;  // 0 - 255
constexpr float VOLUME = 0.3f;      // 0.0 - 1.0

I2SClass i2s;
Adafruit_SSD1306 display(128, 64, &Wire, -1, 400000, 400000);  // -1: kein Reset-Pin
Adafruit_NeoPixel pixels(NUM_PIXELS, PIN_PIXEL, NEO_GRB + NEO_KHZ800);
GestureDetector detector;

bool audioOk = false;
uint8_t oledAddress = 0;    // 0: noch nicht gefunden
uint8_t sensorAddress = 0;  // 0: noch nicht gefunden
Vec3 gyroBias;

// ---------------------------------------------------------------- Display

bool i2cDeviceAt(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

// Gibt Text zentriert aus; Größe 1 = 6x8 Pixel pro Zeichen.
void printCentered(const char *text, int y, int size) {
  display.setTextSize(size);
  display.setCursor((128 - (int)strlen(text) * 6 * size) / 2, y);
  display.print(text);
}

// Leert den Bildschirm. Gibt false zurück, wenn kein Display da ist.
bool startScreen() {
  for (uint8_t address : {0x3C, 0x3D}) {
    // display.begin() allein meldet auch ohne angeschlossenes Display Erfolg.
    if (!oledAddress && i2cDeviceAt(address) &&
        display.begin(SSD1306_SWITCHCAPVCC, address, true, false)) {
      oledAddress = address;
    }
  }
  if (!oledAddress) return false;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  return true;
}

void showStatus(const char *status) {
  if (!startScreen()) return;
  printCentered("Zauberstab", 14, 2);
  printCentered(status, 42, 1);
  display.display();
}

void showSpell(Gesture gesture) {
  if (!startScreen()) return;
  if (gesture == Gesture::PullDown) {
    printCentered("LASSO!", 2, 3);
    printCentered("Carpe Retractum", 29, 1);
    display.drawLine(0, 62, 70, 52, SSD1306_WHITE);  // Seil
    display.drawRoundRect(70, 42, 56, 20, 10, SSD1306_WHITE);  // Schlinge
    display.drawRoundRect(71, 43, 54, 18, 9, SSD1306_WHITE);
  } else if (gesture == Gesture::Circle) {
    printCentered("Wingardium", 12, 2);
    printCentered("Leviosa", 36, 2);
  } else {
    printCentered("LUMOS", 20, 3);
  }
  display.display();
}

// ----------------------------------------------------- Bewegungssensor

void writeSensor(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(sensorAddress);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

// Liest Beschleunigung in g und Drehrate in Grad/s.
bool readSensor(Vec3 &accel, Vec3 &gyro) {
  Wire.beginTransmission(sensorAddress);
  Wire.write(0x3B);  // erstes Messwert-Register
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(sensorAddress, (uint8_t)14) != 14) return false;

  int16_t raw[7];  // Beschl. x/y/z, Temperatur, Gyro x/y/z
  for (int16_t &value : raw) {
    const uint8_t high = Wire.read();
    value = (int16_t)((high << 8) | Wire.read());
  }
  accel = Vec3{(float)raw[0], (float)raw[1], (float)raw[2]} * (1 / 4096.0f);
  gyro = Vec3{(float)raw[4], (float)raw[5], (float)raw[6]} * (1 / 32.8f) - gyroBias;
  return true;
}

// Sucht den Sensor, stellt ihn ein und kalibriert ihn, während der Stab still gehalten wird.
bool startSensor() {
  for (uint8_t address : {0x68, 0x69}) {
    if (!sensorAddress && i2cDeviceAt(address)) sensorAddress = address;
  }
  if (!sensorAddress) return false;

  writeSensor(0x6B, 0x01);  // aufwecken
  delay(100);
  writeSensor(0x1A, 0x03);  // Tiefpassfilter 44 Hz
  writeSensor(0x19, 9);     // 100 Messungen pro Sekunde
  writeSensor(0x1C, 0x10);  // +-8 g
  writeSensor(0x1B, 0x10);  // +-1000 Grad/s
  delay(100);

  showStatus("Bitte still halten");
  gyroBias = Vec3();
  constexpr int SAMPLES = 50;
  while (true) {
    Vec3 accel, gyro, first, accelSum, gyroSum;
    bool still = true;
    for (int i = 0; i < SAMPLES; i++) {
      if (!readSensor(accel, gyro)) {
        sensorAddress = 0;
        return false;
      }
      if (i == 0) first = gyro;
      if ((gyro - first).length() > 10) still = false;
      accelSum = accelSum + accel;
      gyroSum = gyroSum + gyro;
      delay(10);
    }
    if (!still) continue;
    gyroBias = gyroSum * (1.0f / SAMPLES);
    detector.begin(accelSum);
    return true;
  }
}

// Liest den Sensor einmal und gibt die gerade abgeschlossene Geste zurück.
Gesture updateMotion() {
  static uint32_t last = micros();
  const uint32_t now = micros();
  const float dt = min((now - last) / 1e6f, 0.05f);
  last = now;

  Vec3 accel, gyro;
  if (!readSensor(accel, gyro)) {
    sensorAddress = 0;  // loop() sucht ihn dann erneut
    return Gesture::None;
  }
  return detector.update(accel, gyro, dt);
}

// ------------------------------------------------------------------ Zauber

void playSpell(const Spell &spell) {
  constexpr size_t FRAMES = SAMPLE_RATE / 100;  // 10 ms Klang pro Schritt
  static int16_t buf[FRAMES * 2];               // links + rechts
  const uint32_t total = spell.seconds * SAMPLE_RATE;
  Synth synth;

  for (uint32_t pos = 0; pos < total;) {
    const float time = (float)pos / SAMPLE_RATE;
    for (int i = 0; i < NUM_PIXELS; i++) {
      const Rgb c = spell.light(i, time);
      pixels.setPixelColor(i, 255 * constrain(c.r, 0.0f, 1.0f),
                           255 * constrain(c.g, 0.0f, 1.0f),
                           255 * constrain(c.b, 0.0f, 1.0f));
    }
    pixels.show();

    for (size_t i = 0; i < FRAMES; i++, pos++) {
      const float left = total > pos ? (float)(total - pos) / SAMPLE_RATE : 0;
      const float fade = min(left / 0.1f, 1.0f);  // die letzten 100 ms ausblenden
      const float sample = spell.sound(synth, (float)pos / SAMPLE_RATE) * fade;
      buf[2 * i] = buf[2 * i + 1] = constrain(sample, -1.0f, 1.0f) * VOLUME * 32767;
    }
    if (audioOk) {
      audioOk = i2s.write((uint8_t *)buf, sizeof(buf)) == sizeof(buf);
    } else {
      delay(10);
    }

    // Weiter verfolgen, wo oben ist; Gesten werden während eines Zaubers ignoriert.
    if (sensorAddress) updateMotion();
  }
  pixels.clear();
  pixels.show();
  detector.clear();
}

void castSpell(Gesture gesture) {
  const Spell &spell = gesture == Gesture::PullDown ? LASSO
                       : gesture == Gesture::Circle ? LEVIOSA
                                                    : LUMOS;
  showSpell(gesture);
  const uint32_t start = millis();
  playSpell(spell);
  Serial.printf("Spell: %s (%lu ms, audio %s)\n", spell.name, millis() - start,
                audioOk ? "ok" : "error");
}

void setup() {
  Serial.begin(115200);

  pixels.begin();
  pixels.setBrightness(BRIGHTNESS);
  pixels.show();  // LEDs zu Beginn aus

  Wire.begin(PIN_SDA, PIN_SCL, 400000);

  i2s.setPins(PIN_BCLK, PIN_LRC, PIN_DIN);
  audioOk = i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT,
                      I2S_SLOT_MODE_STEREO);
}

void loop() {
  if (!sensorAddress) {
    if (!startSensor()) {
      static bool demoDone = false;
      if (!demoDone) {
        for (Gesture gesture : {Gesture::PullDown, Gesture::Circle, Gesture::Wave}) {
          castSpell(gesture);
          delay(1000);
        }
        demoDone = true;
      }
      showStatus("Kein Sensor");
      Serial.println("No motion sensor found (SDA = D4, SCL = D5)");
      delay(1000);
      return;
    }
    showStatus("Bereit");
    Serial.printf("Ready: sensor 0x%02X, OLED 0x%02X\n", sensorAddress, oledAddress);
  }

  const Gesture gesture = updateMotion();
  if (gesture != Gesture::None) {
    castSpell(gesture);
    showStatus("Bereit");
  }
  delay(10);
}
