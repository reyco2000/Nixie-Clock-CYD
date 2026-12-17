#pragma once
#include <stdint.h>

// Counts seconds from millis(); call tick() often so a millis() wrap is harmless.
class TimeKeeper {
 public:
  void tick(uint32_t nowMs) {
    uint32_t elapsed = (nowMs - baseMs) / 1000;
    baseMs += elapsed * 1000;
    if (isValid) utc += elapsed;
  }
  // subMs: how far into the second the epoch already is, so seconds turn over on time.
  void setUtc(uint32_t epoch, uint32_t nowMs, uint32_t subMs = 0) { set(epoch, nowMs - subMs, false); }
  void setManualLocal(uint32_t localEpoch, uint32_t nowMs) {
    set(localEpoch - offsetMinutes * 60, nowMs, true);
  }
  // Manual time is what the owner read off another clock, so it must not shift.
  void setOffsetMinutes(int minutes) {
    if (isManual) utc += (offsetMinutes - minutes) * 60;
    offsetMinutes = minutes;
  }
  bool valid() const { return isValid; }
  bool manual() const { return isManual; }
  uint32_t local() const { return utc + offsetMinutes * 60; }

 private:
  void set(uint32_t epoch, uint32_t nowMs, bool byHand) {
    utc = epoch;
    baseMs = nowMs;
    isValid = true;
    isManual = byHand;
  }
  uint32_t utc = 0, baseMs = 0;
  int32_t offsetMinutes = 0;
  bool isValid = false, isManual = false;
};
