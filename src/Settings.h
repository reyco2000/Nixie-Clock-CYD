#pragma once
#include <Arduino.h>
#include "core/TouchMap.h"

// Everything the clock remembers across power loss.
class Settings {
 public:
  void begin();
  void saveWifi(const String& newSsid, const String& newPass);
  void saveTimezone(int minutes);
  void saveCalibration(const TouchCal& newCal);
  void saveLastLocal(uint32_t epoch);
  bool hasWifi() const { return ssid.length() > 0; }

  // False until the login stored by the pre-touchscreen firmware was looked for.
  bool importDone = false;
  void markImportDone();

  String ssid, pass;
  int tzMinutes = -300;
  TouchCal cal = DEFAULT_TOUCH_CAL;
  uint32_t lastLocal = 0;
};
