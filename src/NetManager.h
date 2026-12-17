#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <functional>
#include <vector>
#include "Settings.h"
#include "core/ConnectAttempt.h"

struct NetInfo {
  String ssid;
  int rssi;
  bool locked;
};

enum class NetResult { None, Connected, Failed };

// One connection routine shared by the touchscreen and the phone page.
// The saved login is replaced only after a new one has actually connected.
class NetManager {
 public:
  explicit NetManager(Settings& settings) : settings(settings) {}

  void begin();
  void loop();

  bool connected() const;
  bool busy() const { return attempt.active(); }
  void connectSaved();
  void tryNew(const String& ssid, const String& pass);
  void abandon();
  NetResult takeResult();
  bool tryingNew() const { return isNew; }
  const char* failureText() const;
  const String& targetSsid() const { return ssid; }
  const String& targetPass() const { return pass; }

  void startPortal();
  void stopPortal();
  bool phoneJoined() { return portalOpen && WiFi.softAPgetStationNum() > 0; }

  void startScan();
  bool takeScan(std::vector<NetInfo>& out);

  bool autoRetry = true;
  std::function<void(int)> onPhoneTimezone;
  std::function<void()> onPhoneConnect;

 private:
  void start(const String& newSsid, const String& newPass, bool asNew);
  void join();
  void installPages();
  void handleSave();

  Settings& settings;
  WiFiManager wm;
  ConnectAttempt attempt{20000};
  NetResult result = NetResult::None;
  String ssid, pass, tzField;
  std::unique_ptr<WiFiManagerParameter> tzParam;
  bool isNew = false, portalOpen = false, scanning = false;
  bool phonePending = false, lastFailed = false;
  uint32_t phoneAt = 0, idleSince = 0, rejoinAt = 0;
};
