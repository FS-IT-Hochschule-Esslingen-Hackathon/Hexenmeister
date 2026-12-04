// ============================================================================
//  imu.cpp – MPU-6050 ohne Library, direkt über Register
//  Die Werte stammen aus dem Datenblatt ("Register Map") des MPU-6050.
// ============================================================================
#include "imu.h"
#include <Wire.h>

// I²C-Adresse des Sensors (0x69, wenn AD0 auf 3.3V liegt)
static const uint8_t MPU = 0x68;

// Register-Nummern
static const uint8_t REG_SMPLRT_DIV   = 0x19;  // Abtastraten-Teiler
static const uint8_t REG_CONFIG       = 0x1A;  // Tiefpassfilter
static const uint8_t REG_GYRO_CONFIG  = 0x1B;  // Gyro-Messbereich
static const uint8_t REG_ACCEL_CONFIG = 0x1C;  // Beschleunigungs-Messbereich
static const uint8_t REG_ACCEL_XOUT_H = 0x3B;  // Ab hier liegen alle 14 Messbytes
static const uint8_t REG_GYRO_XOUT_H  = 0x43;  // Ab hier die 6 Gyro-Bytes
static const uint8_t REG_PWR_MGMT_1   = 0x6B;  // Aufwecken / Taktquelle
static const uint8_t REG_WHO_AM_I     = 0x75;  // Sensor-ID (Verbindungstest)

// Umrechnung Rohwert -> echte Einheit (Rohwert / Faktor)
static const float ACC_LSB_PER_G    = 4096.0;  // ±8 g:      32768 / 8    = 4096
static const float GYRO_LSB_PER_DPS = 32.8;    // ±1000 °/s: 32768 / 1000 ≈ 32,8

// Gyro-Nullpunkt (Bias) aus der Kalibrierung, in Rohwert-Einheiten
static float gbx = 0, gby = 0, gbz = 0;

// Einen Wert in ein Register schreiben
static void writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

// Ein Byte aus einem Register lesen ("repeated start": erst Register wählen, dann lesen)
static uint8_t readReg(uint8_t reg) {
  Wire.beginTransmission(MPU);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU, (uint8_t)1);
  return Wire.read();
}

// Gyro-Rohwerte lesen (Big-Endian: High-Byte zuerst, getrennte Statements)
static void readGyroRaw(int16_t &x, int16_t &y, int16_t &z) {
  Wire.beginTransmission(MPU);
  Wire.write(REG_GYRO_XOUT_H);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU, (uint8_t)6);
  x = (Wire.read() << 8); x |= Wire.read();
  y = (Wire.read() << 8); y |= Wire.read();
  z = (Wire.read() << 8); z |= Wire.read();
}

bool imuInit() {
  Wire.begin(D4, D5);      // SDA = D4, SCL = D5
  Wire.setClock(400000);   // 400 kHz "Fast Mode"

  // MPU-6050 antwortet 0x68, MPU-6500 0x70. 0x00/0xFF = Verkabelung prüfen!
  uint8_t id = readReg(REG_WHO_AM_I);
  Serial.printf("WHO_AM_I = 0x%02X\n", id);

  writeReg(REG_PWR_MGMT_1, 0x01);    // aufwecken, Gyro-Takt als Taktquelle
  delay(100);
  writeReg(REG_CONFIG, 0x03);        // Tiefpass ~44 Hz
  writeReg(REG_SMPLRT_DIV, 9);       // 1000 Hz / (1 + 9) = 100 Hz
  writeReg(REG_ACCEL_CONFIG, 0x10);  // ±8 g
  writeReg(REG_GYRO_CONFIG, 0x10);   // ±1000 °/s

  return id != 0x00 && id != 0xFF;
}

void imuCalibrate() {
  delay(200);
  const int N = 200;                 // ca. 1 s still liegen lassen
  gbx = gby = gbz = 0;
  for (int i = 0; i < N; i++) {
    int16_t x, y, z;
    readGyroRaw(x, y, z);
    gbx += x; gby += y; gbz += z;
    delay(5);
  }
  gbx /= N; gby /= N; gbz /= N;
}

void readSample(float out[6]) {
  // 14 Bytes ab 0x3B: AccX, AccY, AccZ, Temp, GyroX, GyroY, GyroZ (je 2 Byte)
  Wire.beginTransmission(MPU);
  Wire.write(REG_ACCEL_XOUT_H);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU, (uint8_t)14);

  int16_t raw[7];
  for (int i = 0; i < 7; i++) {
    uint8_t hi = Wire.read();        // High-Byte
    uint8_t lo = Wire.read();        // Low-Byte
    raw[i] = (int16_t)((hi << 8) | lo);
  }

  // raw[3] = Temperatur, wird nicht gebraucht
  out[0] = raw[0] / ACC_LSB_PER_G;
  out[1] = raw[1] / ACC_LSB_PER_G;
  out[2] = raw[2] / ACC_LSB_PER_G;
  out[3] = (raw[4] - gbx) / GYRO_LSB_PER_DPS;
  out[4] = (raw[5] - gby) / GYRO_LSB_PER_DPS;
  out[5] = (raw[6] - gbz) / GYRO_LSB_PER_DPS;
}
