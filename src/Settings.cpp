#include "Settings.h"
#include <Preferences.h>

static Preferences prefs;

void Settings::begin() {
  prefs.begin("nixie", false);
  importDone = prefs.getBool("import", false);
  ssid = prefs.getString("ssid", "");
  pass = prefs.getString("pass", "");
  tzMinutes = prefs.getInt("tz", tzMinutes);
  lastLocal = prefs.getUInt("last", 0);
  TouchCal stored;
  if (prefs.getBytes("cal", &stored, sizeof stored) == sizeof stored) cal = stored;
}

void Settings::saveWifi(const String& newSsid, const String& newPass) {
  if (newSsid == ssid && newPass == pass) return;
  ssid = newSsid;
  pass = newPass;
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
}

void Settings::saveTimezone(int minutes) {
  if (minutes == tzMinutes) return;
  tzMinutes = minutes;
  prefs.putInt("tz", minutes);
}

void Settings::saveCalibration(const TouchCal& newCal) {
  cal = newCal;
  prefs.putBytes("cal", &cal, sizeof cal);
}

void Settings::saveLastLocal(uint32_t epoch) {
  lastLocal = epoch;
  prefs.putUInt("last", epoch);
}

void Settings::markImportDone() {
  importDone = true;
  prefs.putBool("import", true);
}
