#pragma once
#include <stdint.h>

// One tap per press. Contact can drop out briefly mid-press, so a new tap needs a clear gap.
class TapDetector {
 public:
  bool update(bool touched, uint32_t now) {
    if (!touched) return false;
    bool isNew = now - lastTouched > 150;
    lastTouched = now;
    return isNew;
  }
  // A finger already down does not count as a tap.
  void ignoreCurrent(uint32_t now) { lastTouched = now; }

 private:
  uint32_t lastTouched = 0;
};
