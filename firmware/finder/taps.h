#pragma once
#include <stdint.h>

// Counts presses that land close together; a long press cancels the count.
struct TapCounter {
  int needed = 3;
  uint32_t maxGapMs = 700;   // from one press to the next
  uint32_t maxHoldMs = 600;  // holding longer than this is not a tap
  int count = 0;
  bool down = false;
  uint32_t lastPressAt = 0;

  bool onPress(uint32_t now) {
    down = true;
    if (count > 0 && now - lastPressAt > maxGapMs) count = 0;
    count++;
    lastPressAt = now;
    if (count >= needed) {
      count = 0;
      return true;
    }
    return false;
  }

  void onRelease(uint32_t now) {
    down = false;
    if (now - lastPressAt > maxHoldMs) count = 0;
  }

  bool update(bool touching, uint32_t now) {
    if (touching && !down) return onPress(now);
    if (!touching && down) onRelease(now);
    return false;
  }
};
