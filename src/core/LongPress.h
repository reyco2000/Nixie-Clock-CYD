#pragma once
#include <stdint.h>

class LongPress {
 public:
  explicit LongPress(uint32_t holdMs) : holdMs(holdMs) {}

  // True exactly once per hold, when the hold time is reached.
  bool update(bool down, uint32_t now) {
    if (!down) {
      held = fired = false;
      return false;
    }
    if (!held) {
      held = true;
      since = now;
    }
    if (fired || now - since < holdMs) return false;
    fired = true;
    return true;
  }

  // 0 during the first second so a short tap shows nothing.
  float progress(uint32_t now) const {
    if (!held || fired || now - since < 1000) return 0;
    float p = float(now - since) / holdMs;
    return p > 1 ? 1 : p;
  }

 private:
  uint32_t holdMs, since = 0;
  bool held = false, fired = false;
};
