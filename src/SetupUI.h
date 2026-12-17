#pragma once
#include <lvgl.h>
#include <functional>
#include <vector>
#include "DisplayManager.h"
#include "NetManager.h"
#include "core/ClockMath.h"

struct SetupActions {
  std::function<void()> scan;
  std::function<void(const String& ssid, const String& pass)> connect;
  std::function<void()> stopConnecting;
  std::function<void(const DateTime&)> setTime;
  std::function<void(int minutes)> setTimezone;
  std::function<void(const TouchCal&)> setCalibration;
  std::function<void()> cancel;
};

// LVGL setup screens. Reports what the owner chose; does no networking itself.
class SetupUI {
 public:
  SetupUI(DisplayManager& display, SetupActions actions) : display(display), actions(actions) {}

  void open(bool canCancel, int tzMinutes, const DateTime& startTime);
  void close();
  void loop();

  void setNetworks(const std::vector<NetInfo>& found);
  void showConnecting(const String& ssid, const String& pass);
  void showFailure(const char* reason);
  void showConnected();
  void startCalibration() { go(Screen::Calibrate); }
  uint32_t idleMs() const { return lv_display_get_inactive_time(nullptr); }

 private:
  enum class Screen { None, Home, Networks, OtherNetwork, Password, Connecting, Failed, Connected, DateAndTime, Timezone, Calibrate };

  void go(Screen s) { next = s; }  // Applied in loop(), never inside an LVGL event
  void build(Screen s);
  void buildHome();
  void buildNetworks();
  void fillNetworks();
  void buildTyping();
  void buildStatus();
  void buildDateTime();
  void buildTimezone();
  void buildCalibrate();
  void calibrationStep();
  void updateDays();
  DateTime pickedTime() const;

  void initLvgl();
  lv_obj_t* header(const char* icon, const char* title, Screen back);
  lv_obj_t* headerButton(const char* icon, lv_event_cb_t cb);
  lv_obj_t* tile(int col, int row, const char* name, lv_event_cb_t cb);
  lv_obj_t* roller(const char* label, const char* options, int selected, int x, int width);
  void onTypingDone();

  DisplayManager& display;
  SetupActions actions;

  bool ready = false, isOpen = false, canCancel = false;
  Screen current = Screen::None, next = Screen::None, backTo = Screen::Home;
  lv_obj_t *root = nullptr, *list = nullptr, *input = nullptr, *hint = nullptr;
  lv_obj_t *year = nullptr, *month = nullptr, *day = nullptr, *hour = nullptr, *minute = nullptr, *zone = nullptr;

  std::vector<NetInfo> networks;
  bool scanned = false;
  String ssid, pass, failure;
  int tzMinutes = 0;
  DateTime startTime;

  lv_obj_t* target = nullptr;
  int calPoint = 0, calSamples = 0;
  long calSumX = 0, calSumY = 0;
  int calX[2], calY[2];
  bool calReleased = false;
  uint32_t calTouchedAt = 0, calPolledAt = 0;
};
