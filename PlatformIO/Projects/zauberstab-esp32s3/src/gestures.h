// Erkennt Stabbewegungen aus Beschleunigungs- und Gyroskop-Werten.
// Funktioniert unabhängig von der Einbaulage des Sensors, weil es verfolgt, wo oben ist.
#pragma once
#include <math.h>

// --- Feineinstellung: kleinere Werte lösen eine Geste leichter aus ---
constexpr float PULL_SPEED = 1.5f;     // m/s nach unten
constexpr float CIRCLE_ANGLE = 290.0f;  // Grad für einen vollen Kreis
constexpr int WAVE_COUNT = 4;          // Schwünge: links, rechts, links, rechts
constexpr float WAVE_RATE = 120.0f;    // Grad/s pro Schwung

struct Vec3 {
  float x = 0, y = 0, z = 0;
  Vec3 operator+(const Vec3 &o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vec3 operator-(const Vec3 &o) const { return {x - o.x, y - o.y, z - o.z}; }
  Vec3 operator*(float f) const { return {x * f, y * f, z * f}; }
  float dot(const Vec3 &o) const { return x * o.x + y * o.y + z * o.z; }
  Vec3 cross(const Vec3 &o) const {
    return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
  }
  float length() const { return sqrtf(dot(*this)); }
  Vec3 unit() const {
    const float len = length();
    return len > 0 ? *this * (1 / len) : *this;
  }
};

enum class Gesture { None, PullDown, Circle, Wave };

class GestureDetector {
 public:
  // restAccel: Beschleunigungswert, während der Stab still gehalten wird.
  void begin(const Vec3 &restAccel) {
    up = restAccel.unit();
    clear();
  }

  // Vergisst die aktuelle Bewegung, merkt sich aber weiter, wo oben ist.
  void clear() {
    speed = downSpeed = calmTime = 0;
    turn = lastRate = Vec3();
    peakRate = 0;
    waves = waveSide = 0;
    waveAge = 0;
  }

  // accel in g, gyro in Grad/s, dt in Sekunden.
  Gesture update(const Vec3 &accel, const Vec3 &gyro, float dt) {
    const float accelLen = accel.length();
    up = (up - (gyro * (float)(M_PI / 180)).cross(up) * dt).unit();
    if (fabsf(accelLen - 1) < 0.15f) {
      up = (up + (accel * (1 / accelLen) - up) * 0.02f).unit();
    }

    if (circleDone(gyro, dt)) return finish(Gesture::Circle);
    if (waveDone(gyro.dot(up), dt)) return finish(Gesture::Wave);

    speed += (accel.dot(up) - 1) * 9.81f * dt;
    speed *= 1 - dt;  // langsam vergessen, damit sich Sensorfehler nicht aufsummieren
    downSpeed = fmaxf(downSpeed, -speed);

    // Ein Zug zählt erst, wenn der Stab stillsteht, damit die untere Hälfte
    // eines Kreises nicht für einen Zug gehalten wird.
    const bool calm = gyro.length() < 60 && fabsf(accelLen - 1) < 0.2f;
    calmTime = calm ? calmTime + dt : 0;
    if (calmTime >= 0.12f) {
      const bool pulled = downSpeed >= PULL_SPEED;
      return finish(pulled ? Gesture::PullDown : Gesture::None);
    }
    return Gesture::None;
  }

 private:
  Gesture finish(Gesture gesture) {
    clear();
    return gesture;
  }

  // Beim Kreiszeichnen dreht sich die Drehachse selbst um 360 Grad.
  bool circleDone(const Vec3 &gyro, float dt) {
    const float rate = gyro.length();
    peakRate = fmaxf(rate, peakRate * (1 - dt));
    if (rate < 50 || rate < 0.25f * peakRate) {
      turn = lastRate = Vec3();
      return false;
    }
    if (lastRate.length() > 0) {
      const Vec3 normal = lastRate.cross(gyro);
      const float angle = atan2f(normal.length(), lastRate.dot(gyro));
      turn = turn + normal.unit() * (angle * (float)(180 / M_PI));
    }
    lastRate = gyro;
    return turn.length() >= CIRCLE_ANGLE;
  }

  // Zählt schnelle Schwünge, die zwischen links und rechts wechseln.
  bool waveDone(float yawRate, float dt) {
    waveAge += dt;
    if (waveAge > 0.6f) waves = waveSide = 0;
    if (fabsf(yawRate) >= WAVE_RATE) {
      const int side = yawRate > 0 ? 1 : -1;
      if (side != waveSide) waves++;
      waveSide = side;
      waveAge = 0;
    }
    return waves >= WAVE_COUNT;
  }

  Vec3 up;
  float speed, downSpeed, calmTime;
  Vec3 turn, lastRate;
  float peakRate;
  int waves, waveSide;
  float waveAge;
};
