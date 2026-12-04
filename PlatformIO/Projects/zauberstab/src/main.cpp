/*
 * ============================================================================
 *  ZAUBERSTAB (magic wand) – reading a motion sensor
 * ============================================================================
 *
 *  WHAT THIS PROGRAM DOES
 *  ----------------------
 *  It talks to an MPU-6050 (or compatible, e.g. MPU-6500) motion sensor.
 *  The sensor measures two things, each along 3 axes (X, Y, Z):
 *
 *    1. Acceleration  ("accelerometer") – how strongly the wand is pushed or
 *       pulled in a direction. Unit: g  (1 g = Earth's gravity).
 *       When the wand lies still, one axis shows about 1.0 g (gravity).
 *
 *    2. Rotation speed ("gyroscope") – how fast the wand is turning.
 *       Unit: degrees per second (°/s). Lying still = about 0.
 *
 *  100 times per second the program reads all values and sends them to
 *  the computer as one line of text, like this:
 *
 *      ax,ay,az,gx,gy,gz
 *      0.012,-0.034,1.002,0.30,-1.22,0.06
 *
 *  ("a" = acceleration, "g" = gyroscope, then the axis letter.)
 *
 *  HOW TO SEE THE DATA
 *  -------------------
 *  In PlatformIO open the "Serial Monitor" and set the speed to 115200 baud.
 *  (The Arduino IDE "Serial Plotter" can even draw the values as graphs.)
 *
 *  WIRING (sensor -> microcontroller board)
 *  ----------------------------------------
 *    VCC -> 3.3V
 *    GND -> GND
 *    SDA -> pin D4   (data line)
 *    SCL -> pin D5   (clock line)
 *
 *  The sensor and the board talk over "I2C": a simple 2-wire connection.
 *  SDA carries the data bits, SCL is the "beat" that says when a bit is valid.
 * ============================================================================
 */


// ---------------------------------------------------------------------------
//  LIBRARIES
//  "#include" pulls in ready-made code written by others, so we don't have
//  to write everything ourselves.
// ---------------------------------------------------------------------------
#include <Arduino.h>   // Basic Arduino functions: Serial, delay(), micros(), pins ...
#include <Wire.h>      // The "Wire" library handles I2C communication for us

#define PLOT 1   // 1 = Teleplot-Graph, 0 = CSV für Edge Impulse


// ---------------------------------------------------------------------------
//  CONSTANTS
//  "const" means: this value never changes while the program runs.
//  "uint8_t" is a number type: an Unsigned INTeger with 8 bits,
//  i.e. a whole number from 0 to 255 (= exactly one byte).
//
//  Numbers starting with "0x" are written in hexadecimal (base 16).
//  Example: 0x68 = 6*16 + 8 = 104 in normal (decimal) numbers.
//  Datasheets almost always use hex, so we do too.
// ---------------------------------------------------------------------------

// The I2C address of the sensor. Several devices can share the same two
// wires, so each one has its own address – like a house number.
// The MPU-6050 uses 0x68 (or 0x69 if its AD0 pin is connected to 3.3V).
const uint8_t MPU = 0x68;

// "Registers" are numbered storage boxes inside the sensor.
// Writing into some of them changes the sensor's settings,
// reading from others gives us the measured values.
// The numbers come from the sensor's datasheet ("register map").
const uint8_t REG_SMPLRT_DIV   = 0x19;  // Sample rate divider: how often the sensor measures
const uint8_t REG_CONFIG       = 0x1A;  // General config, incl. a low-pass filter (smooths noise)
const uint8_t REG_GYRO_CONFIG  = 0x1B;  // Gyroscope measuring range
const uint8_t REG_ACCEL_CONFIG = 0x1C;  // Accelerometer measuring range
const uint8_t REG_ACCEL_XOUT_H = 0x3B;  // First register of the measured data (all 14 data bytes start here)
const uint8_t REG_PWR_MGMT_1   = 0x6B;  // Power management: sleep / wake up, clock source
const uint8_t REG_WHO_AM_I     = 0x75;  // Contains the sensor's ID – handy to test the connection

// Conversion factors: raw numbers -> real units.
// The sensor delivers each value as a 16-bit number from -32768 to +32767.
// What that number means depends on the measuring range we choose:
//
//   Accelerometer range ±4 g:   32768 / 4    = 8192 raw units per 1 g
//   Gyroscope range ±1000 °/s:  32768 / 1000 ≈ 32.8 raw units per 1 °/s
//
// So: real value = raw value / factor.
// "float" is a number type with decimal places (e.g. 1.25).
const float ACC_LSB_PER_G = 4096.0;   // vorher 8192.0  (±8 g)  // ±4 g
const float GYRO_LSB_PER_DPS = 32.8;    // ±1000 °/s   (DPS = degrees per second)


// ---------------------------------------------------------------------------
//  HELPER FUNCTION: write one value into one register of the sensor
//
//  A "function" is a named block of code you can call again and again.
//  "void" means it gives nothing back.
//  It takes two inputs ("parameters"):
//     reg = which register (storage box) to write to
//     val = the value to write
// ---------------------------------------------------------------------------
void writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU);  // Start talking to the device with address MPU (0x68)
  Wire.write(reg);              // First byte: which register we want
  Wire.write(val);              // Second byte: the value to store there
  Wire.endTransmission();       // Actually send it and end the conversation
}


// ---------------------------------------------------------------------------
//  HELPER FUNCTION: read one byte from one register of the sensor
//
//  "uint8_t" in front of the name means: this function gives back
//  ("returns") one byte.
//
//  Reading over I2C is a two-step process:
//    1. Tell the sensor WHICH register we want to read.
//    2. Ask the sensor to send us bytes from there.
// ---------------------------------------------------------------------------
uint8_t readReg(uint8_t reg) {
  Wire.beginTransmission(MPU);        // Start talking to the sensor
  Wire.write(reg);                    // Tell it which register we want
  Wire.endTransmission(false);        // "false" = keep the line busy (no stop),
                                      // because we want to read right away ("repeated start")
  Wire.requestFrom(MPU, (uint8_t)1);  // Ask the sensor to send 1 byte
                                      // "(uint8_t)1" just makes sure the 1 has the right type
  return Wire.read();                 // Take the received byte and give it back to the caller
}


float gbx = 0, gby = 0, gbz = 0;   // Gyro-Bias

void readGyroRaw(int16_t &x, int16_t &y, int16_t &z) {
  Wire.beginTransmission(MPU);
  Wire.write(0x43);                // GYRO_XOUT_H
  Wire.endTransmission(false);
  Wire.requestFrom(MPU, (uint8_t)6);
  x = (Wire.read() << 8); x |= Wire.read();
  y = (Wire.read() << 8); y |= Wire.read();
  z = (Wire.read() << 8); z |= Wire.read();
}


// ---------------------------------------------------------------------------
//  setup()  –  runs ONCE when the board is powered on or reset.
//  Here we prepare everything: serial connection, I2C and the sensor.
// ---------------------------------------------------------------------------
void setup() {
  // Start the serial connection (USB) to the computer.
  // 115200 = speed in bits per second ("baud"). The Serial Monitor
  // must be set to the same number, otherwise you only see garbage.
  Serial.begin(115200);

  // Wait 2000 milliseconds (= 2 seconds) so you have time to open the
  // Serial Monitor and don't miss the first messages.
  delay(2000);

  // Start I2C: pin D4 is SDA (data), pin D5 is SCL (clock).
  Wire.begin(D4, D5);

  // Set the I2C speed to 400 000 Hz ("fast mode"). The default is 100 kHz;
  // faster means reading the data takes less time.
  Wire.setClock(400000);

  // Connection test: read the sensor's ID and print it.
  // An MPU-6050 answers 0x68, an MPU-6500 answers 0x70.
  // If you see 0x00 or 0xFF, the wiring or the address is wrong.
  // "%02X" = print the number in hex with at least 2 digits, "\n" = new line.
  Serial.printf("WHO_AM_I = 0x%02X\n", readReg(REG_WHO_AM_I));

  // --- Configure the sensor ---

  // After power-on the sensor is asleep. Writing 0x01 here:
  //  - wakes it up (clears the sleep bit)
  //  - uses the gyroscope's internal clock as timing source (more precise)
  writeReg(REG_PWR_MGMT_1, 0x01);
  delay(100);                        // Give the sensor 100 ms to wake up

  // Turn on the built-in low-pass filter at about 44 Hz.
  // It removes fast jitter/noise so the values are smoother.
  writeReg(REG_CONFIG, 0x03);

  // Measuring rate: internal rate is 1000 Hz, divided by (1 + 9) = 100 Hz.
  // So the sensor produces 100 new measurements per second.
  writeReg(REG_SMPLRT_DIV, 9);

  // Accelerometer measuring range: ±4 g  (matches ACC_LSB_PER_G above).
    writeReg(REG_ACCEL_CONFIG, 0x10);   // vorher 0x08    (±8 g)

  // Gyroscope measuring range: ±1000 °/s  (matches GYRO_LSB_PER_DPS above).
  writeReg(REG_GYRO_CONFIG, 0x10);

    delay(200);
  const int N = 200;               // ca. 1 s still liegen lassen
  for (int i = 0; i < N; i++) {
    int16_t x, y, z;
    readGyroRaw(x, y, z);
    gbx += x; gby += y; gbz += z;
    delay(5);
  }
  gbx /= N; gby /= N; gbz /= N;
}


// ---------------------------------------------------------------------------
//  loop()  –  runs AGAIN AND AGAIN forever, as fast as possible,
//  after setup() is finished.
// ---------------------------------------------------------------------------
void loop() {
  // --- Timing: only continue every 10 ms (= 100 times per second) ---

  // "next" stores the time (in microseconds) when we should read next.
  // "static" means: the variable is created only ONCE and keeps its value
  // between loop() calls (a normal variable would be reset every time).
  // micros() = microseconds since the board started (1 s = 1 000 000 µs).
  // "uint32_t" = whole number 0 ... about 4.3 billion (32 bits).
  static uint32_t next = micros();

  // Is it time yet? If the current time is still before "next",
  // leave loop() right away ("return") – it will be called again immediately.
  // The "(int32_t)" trick makes this comparison still work correctly when
  // micros() overflows and starts again from 0 (after about 71 minutes).
  if ((int32_t)(micros() - next) < 0) return;

  // Schedule the next reading 10 000 µs (= 10 ms) later -> 100 Hz.
  // Adding to "next" (instead of using micros() again) keeps the timing
  // steady, without small delays adding up.
  next += 10000;

  // --- Read all measured values from the sensor in one go ---

  // Tell the sensor we want to start reading at register 0x3B ...
  Wire.beginTransmission(MPU);
  Wire.write(REG_ACCEL_XOUT_H);
  Wire.endTransmission(false);       // no stop, we read right after

  // ... and request 14 bytes in a row. The sensor automatically moves on
  // to the next register after each byte. The 14 bytes are 7 values,
  // each made of 2 bytes (high byte first, then low byte):
  //
  //   raw[0] = accel X    raw[3] = temperature    raw[4] = gyro X
  //   raw[1] = accel Y                            raw[5] = gyro Y
  //   raw[2] = accel Z                            raw[6] = gyro Z
  Wire.requestFrom(MPU, (uint8_t)14);

  // An "array": 7 storage places in a row, named raw[0] to raw[6].
  // "int16_t" = whole number with sign, 16 bits (-32768 ... +32767).
  int16_t raw[7];

  // A "for" loop: repeat the block 7 times, with i = 0, 1, 2, ... 6.
  for (int i = 0; i < 7; i++) {
    uint8_t hi = Wire.read();        // read the high byte (upper 8 bits)
    uint8_t lo = Wire.read();        // read the low byte  (lower 8 bits)

    // Glue the two bytes together into one 16-bit number:
    //   hi << 8   shifts the high byte 8 places to the left
    //             (like multiplying by 256)
    //   | lo      puts the low byte into the empty lower 8 places
    // (int16_t) makes it a signed number, so negative values work.
    raw[i] = (int16_t)((hi << 8) | lo);
  }

  // --- Convert to real units and send to the computer ---

  // printf prints formatted text. Each "%.3f" is a placeholder for a
  // decimal number with 3 digits after the point ("%.2f" = 2 digits).
  // The values after the text fill the placeholders in order.
  // raw[3] (temperature) is not printed – we don't need it here.
  float ax = raw[0] / ACC_LSB_PER_G, ay = raw[1] / ACC_LSB_PER_G, az = raw[2] / ACC_LSB_PER_G;
  float gx = (raw[4] - gbx) / GYRO_LSB_PER_DPS;
  float gy = (raw[5] - gby) / GYRO_LSB_PER_DPS;
  float gz = (raw[6] - gbz) / GYRO_LSB_PER_DPS;

#if PLOT
  Serial.printf(">ax:%.3f\n>ay:%.3f\n>az:%.3f\n>gx:%.2f\n>gy:%.2f\n>gz:%.2f\n",
                ax, ay, az, gx, gy, gz);
#else
  Serial.printf("%.3f,%.3f,%.3f,%.2f,%.2f,%.2f\n", ax, ay, az, gx, gy, gz);
#endif




}
