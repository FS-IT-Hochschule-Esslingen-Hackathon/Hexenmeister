// Hardware test: XIAO ESP32S3 + MAX98357A speaker + SSD1306 OLED + NeoPixel
// Plays a C-E-G-C arpeggio once at startup, then cycles the NeoPixel colors
// and shows the current color and a running timer on the OLED.
#include <Adafruit_GFX.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <ESP_I2S.h>
#include <Wire.h>

// Use the D labels: on the XIAO ESP32S3 these are GPIO3, GPIO4 and GPIO9.
constexpr int PIN_BCLK = D2;
constexpr int PIN_LRC = D3;
constexpr int PIN_DIN = D10;
constexpr int PIN_SDA = D4;
constexpr int PIN_SCL = D5;
constexpr int PIN_PIXEL = D0;

constexpr uint16_t NUM_PIXELS = 8;
constexpr uint8_t BRIGHTNESS = 40;  // 0 - 255

constexpr uint32_t SAMPLE_RATE = 44100;
constexpr float VOLUME = 0.2f;  // 0.0 - 1.0

I2SClass i2s;
Adafruit_SSD1306 display(128, 64, &Wire, -1);  // -1: no reset pin
uint8_t oledAddress = 0;                       // 0: not found yet
Adafruit_NeoPixel pixels(NUM_PIXELS, PIN_PIXEL, NEO_GRB + NEO_KHZ800);
bool audioOk = false;

struct NamedColor {
  const char *name;
  uint32_t rgb;
};
constexpr NamedColor COLORS[] = {
    {"red", 0xFF0000}, {"green", 0x00FF00}, {"blue", 0x0000FF}, {"white", 0xFFFFFF}};
const char *colorName = "off";

// Plays a sine tone; a frequency of 0 plays silence.
// Returns false if the I2S driver did not accept all of the data.
bool playTone(float freq, uint32_t durationMs) {
  constexpr size_t FRAMES = 256;
  static int16_t buf[FRAMES * 2];  // left + right

  const uint32_t total = SAMPLE_RATE * durationMs / 1000;
  const uint32_t fade = SAMPLE_RATE / 100;  // 10 ms fade in/out avoids clicks
  const float step = TWO_PI * freq / SAMPLE_RATE;
  float phase = 0;

  for (uint32_t pos = 0; pos < total;) {
    const size_t n = min<uint32_t>(FRAMES, total - pos);
    for (size_t i = 0; i < n; i++, pos++) {
      const uint32_t edge = min(pos, total - 1 - pos);
      const float gain = edge < fade ? (float)edge / fade : 1.0f;
      const int16_t sample = sinf(phase) * gain * VOLUME * 32767;
      buf[2 * i] = buf[2 * i + 1] = sample;
      phase += step;
      if (phase >= TWO_PI) phase -= TWO_PI;
    }
    const size_t bytes = n * 2 * sizeof(int16_t);
    if (i2s.write((uint8_t *)buf, bytes) != bytes) return false;
  }
  return true;
}

bool i2cDeviceAt(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

// Looks for the OLED at its two possible addresses and initializes it.
// display.begin() alone would also succeed with no display connected.
void findDisplay() {
  for (uint8_t address : {0x3C, 0x3D}) {
    if (i2cDeviceAt(address) &&
        display.begin(SSD1306_SWITCHCAPVCC, address, true, false)) {
      oledAddress = address;
      return;
    }
  }
}

// Switches all pixels to the next color in COLORS.
void nextColor() {
  static size_t index = 0;
  const NamedColor &color = COLORS[index];
  index = (index + 1) % (sizeof(COLORS) / sizeof(COLORS[0]));

  pixels.fill(color.rgb);
  pixels.show();
  colorName = color.name;
}

void drawScreen() {
  display.clearDisplay();
  display.drawRect(0, 0, 128, 64, SSD1306_WHITE);  // all four edges visible?
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(4, 12);
  display.print("Zauberstab");
  display.setTextSize(1);
  display.setCursor(4, 36);
  display.printf("LED: %s", colorName);
  display.setCursor(4, 50);
  display.printf("Running: %lu s", millis() / 1000);
  display.display();
}

void setup() {
  Serial.begin(115200);

  pixels.begin();
  pixels.setBrightness(BRIGHTNESS);
  pixels.show();  // start with the LED off

  Wire.begin(PIN_SDA, PIN_SCL);
  findDisplay();
  if (oledAddress) drawScreen();

  i2s.setPins(PIN_BCLK, PIN_LRC, PIN_DIN);
  audioOk = i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT,
                      I2S_SLOT_MODE_STEREO);
  if (audioOk) {
    for (float freq : {523.25f, 659.25f, 783.99f, 1046.50f}) {
      audioOk &= playTone(freq, 300);
    }
    audioOk &= playTone(0, 100);  // flush the last note with silence
  }
}

void loop() {
  nextColor();

  // Keep looking, so the wiring can be fixed without a restart.
  if (!oledAddress) findDisplay();

  if (oledAddress) {
    drawScreen();
    Serial.printf("OLED at 0x%02X", oledAddress);
  } else {
    Serial.print("OLED not found, I2C devices:");
    for (uint8_t address = 0x08; address < 0x78; address++) {
      if (i2cDeviceAt(address)) Serial.printf(" 0x%02X", address);
    }
  }
  Serial.printf(" | %s | LED %s\n", audioOk ? "audio sent" : "I2S error",
                colorName);
  delay(1000);
}
