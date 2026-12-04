// ============================================================================
//  imu.h – MPU-6050 (GY-521) direkt über I²C-Register ansprechen
//
//  Verkabelung: SDA -> D4, SCL -> D5, VCC -> 3.3V, GND -> GND, Adresse 0x68
//  Einstellungen (NICHT ändern, das Modell wurde damit trainiert):
//    100 Hz, Tiefpass ~44 Hz, ±8 g (4096 LSB/g), ±1000 °/s (32,8 LSB/(°/s))
// ============================================================================
#pragma once
#include <Arduino.h>

// Sensor aufwecken und konfigurieren. Gibt WHO_AM_I auf Serial aus.
// Rückgabe false, wenn der Sensor nicht antwortet (0x00 / 0xFF).
bool imuInit();

// Gyro-Nullpunkt messen: 200 Samples mitteln. Stab dabei STILL halten!
void imuCalibrate();

// Einen Messwert lesen: out = {ax, ay, az, gx, gy, gz}
// ax..az in g, gx..gz in °/s (Gyro-Bias bereits abgezogen)
void readSample(float out[6]);
