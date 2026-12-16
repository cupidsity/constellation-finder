#pragma once
#include <stdint.h>

inline int batteryPercent(float v) {
  static const float volts[] = {3.30f, 3.50f, 3.60f, 3.70f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
  static const int pct[] = {0, 5, 15, 30, 50, 65, 80, 92, 100};
  if (v <= volts[0]) return 0;
  if (v >= volts[8]) return 100;
  for (int i = 1; i < 9; i++)
    if (v < volts[i]) return pct[i - 1] + (int)((pct[i] - pct[i - 1]) * (v - volts[i - 1]) / (volts[i] - volts[i - 1]));
  return 100;
}

// Guesses charging from the battery voltage: plugging in makes it jump up,
// unplugging makes it drop, and over a few minutes it rises while charging.
class BatteryWatch {
 public:
  float volts = 0;
  bool charging = false;

  void add(float v, uint32_t nowMs) {
    if (volts == 0) {
      volts = v;
      startTrend(nowMs);
      charging = v >= 4.15f;
      return;
    }
    float diff = v - volts;
    if (diff > JUMP) {
      charging = true;
      volts = v;
      startTrend(nowMs);
      return;
    }
    if (diff < -JUMP) {
      charging = false;
      volts = v;
      startTrend(nowMs);
      return;
    }
    volts += diff * 0.2f;
    if (nowMs - trendStartMs >= TREND_MS) {
      float perMinute = (volts - trendStartVolts) / (TREND_MS / 60000.0f);
      if (perMinute > 0.003f) charging = true;
      else if (perMinute < -0.002f) charging = false;
      startTrend(nowMs);
    }
  }

 private:
  static constexpr float JUMP = 0.05f;
  static constexpr uint32_t TREND_MS = 180000;
  float trendStartVolts = 0;
  uint32_t trendStartMs = 0;

  void startTrend(uint32_t nowMs) {
    trendStartVolts = volts;
    trendStartMs = nowMs;
  }
};
