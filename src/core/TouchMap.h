#pragma once
#include <stdint.h>
#include <stdlib.h>

struct TouchCal {
  int16_t xMin, xMax, yMin, yMax;
};

static const TouchCal DEFAULT_TOUCH_CAL = {300, 3700, 400, 3700};

inline int mapAxis(int raw, int min, int max, int size) {
  long v = long(raw - min) * size / (max - min);
  return v < 0 ? 0 : v >= size ? size - 1 : int(v);
}

// Raw readings a and b were taken at screen positions pa and pb. A swapped
// direction (b < a) is fine; readings too close together are not.
inline bool calibrateAxis(int a, int b, int pa, int pb, int size, int16_t& min, int16_t& max) {
  if (abs(b - a) < 1500) return false;
  float perPixel = float(b - a) / (pb - pa);
  min = int16_t(a - pa * perPixel);
  max = int16_t(min + size * perPixel);
  return true;
}
