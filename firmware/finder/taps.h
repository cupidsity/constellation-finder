#pragma once
#include <stdint.h>

// Counts quick taps and reports once when `needed` of them land close together.
struct TapCounter {
  int needed = 3;
  uint32_t maxHoldMs = 400;  // a press longer than this is not a tap
  uint32_t maxGapMs = 500;   // from one tap's release to the next press
  int count = 0;
  bool down = false;
  uint32_t downAt = 0, lastTapAt = 0;

  bool update(bool touching, uint32_t now) {
    if (touching && !down) {
      down = true;
      downAt = now;
      if (count > 0 && now - lastTapAt > maxGapMs) count = 0;
    } else if (!touching && down) {
      down = false;
      if (now - downAt <= maxHoldMs) {
        count++;
        lastTapAt = now;
        if (count >= needed) {
          count = 0;
          return true;
        }
      } else {
        count = 0;
      }
    } else if (!down && count > 0 && now - lastTapAt > maxGapMs) {
      count = 0;
    }
    return false;
  }
};
