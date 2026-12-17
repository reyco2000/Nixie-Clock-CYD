#pragma once
#include <Arduino.h>
#include "core/ClockMath.h"
#include "core/TimeKeeper.h"

class TimeManager {
 public:
  void begin(int tzMinutes) { keeper.setOffsetMinutes(tzMinutes); }
  void loop(bool online);
  void setManual(const DateTime& t);
  void setTimezone(int minutes) { keeper.setOffsetMinutes(minutes); }
  bool valid() const { return keeper.valid(); }
  uint32_t localEpoch() const { return keeper.local(); }
  DateTime now() const { return fromEpoch(keeper.local()); }

 private:
  TimeKeeper keeper;
  bool wasOnline = false;
  uint32_t askedAt = 0;
};
