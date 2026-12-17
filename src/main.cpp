// NixieClock (C) 2024 By Reinaldo Torres
// Nixie-style clock for the ESP32 CYD, set by NTP or by hand.
#define ESP_DRD_USE_EEPROM true
#define DRD_TIMEOUT 10
#define DRD_ADDRESS 0
#include <ESP_DoubleResetDetector.h>

#include "DisplayManager.h"
#include "NetManager.h"
#include "Settings.h"
#include "SetupUI.h"
#include "TimeManager.h"
#include "core/LongPress.h"
#include "core/TapDetector.h"

static const int BOOT_PIN = 0;
static const uint32_t HOLD_MS = 5000;
static const uint32_t CONNECTED_SCREEN_MS = 3000;  // Also lets the phone page show the result
static const uint32_t UNTOUCHED_MS = 30000;
static const uint32_t DATE_SCREEN_MS = 15000;
static const uint32_t COUNTDOWN_SCREEN_MS = 60000;

enum class Mode { Waiting, Clock, Setup };
enum class Page { Clock, Date, Christmas, NewYear };  // Each tap moves to the next

static void setTimezone(int minutes);
static void leaveSetup();

static Settings settings;
static DisplayManager display;
static TimeManager timeManager;
static NetManager net(settings);
static DoubleResetDetector* drd;
static LongPress bootHold(HOLD_MS);

static Mode mode = Mode::Waiting;
static bool setupOpenedItself = false;
static uint32_t closeSetupAt = 0;
static bool waitingForTimeShown = false;
static TapDetector tap;
static Page page = Page::Clock;
static uint32_t pageShownAt = 0;
static uint32_t shownSecond = 0;

static SetupUI ui(display, {
    [] { net.startScan(); },
    [](const String& ssid, const String& pass) {
      net.tryNew(ssid, pass);
      ui.showConnecting(ssid, pass);
    },
    [] { net.abandon(); },
    [](const DateTime& t) {
      timeManager.setManual(t);
      settings.saveLastLocal(timeManager.localEpoch());
      leaveSetup();
    },
    setTimezone,
    [](const TouchCal& cal) {
      settings.saveCalibration(cal);
      display.setCalibration(cal);
    },
    [] { leaveSetup(); },
});

static void setTimezone(int minutes) {
  settings.saveTimezone(minutes);
  timeManager.setTimezone(minutes);
}

static void enterWaiting() {
  mode = Mode::Waiting;
  waitingForTimeShown = false;
  display.showMessage("Connecting to WiFi", net.busy() ? net.targetSsid().c_str() : "");
}

static void enterClock() {
  mode = Mode::Clock;
  page = Page::Clock;
  shownSecond = 0;
  tap.ignoreCurrent(millis());
  display.showClock();
}

static void enterSetup(bool openedItself) {
  mode = Mode::Setup;
  setupOpenedItself = openedItself;
  closeSetupAt = 0;
  DateTime start = {2026, 1, 1, 12, 0, 0, 0};
  if (timeManager.valid()) start = timeManager.now();
  else if (plausibleEpoch(settings.lastLocal)) start = fromEpoch(settings.lastLocal);
  if (net.busy()) net.abandon();
  net.startPortal();
  ui.open(settings.hasWifi() || timeManager.valid(), settings.tzMinutes, start);
}

static bool leaving = false;
static void leaveSetup() { leaving = true; }  // Finished in loop(), outside the LVGL event

static void finishSetup() {
  leaving = false;
  ui.close();
  net.stopPortal();
  net.autoRetry = true;
  if (net.busy() && net.tryingNew()) net.abandon();
  if (!net.connected() && !net.busy()) net.connectSaved();
  if (timeManager.valid()) enterClock();
  else enterWaiting();
}

void setup() {
  Serial.begin(115200);
  Serial.println("Nixie Clock - Starting...");
  pinMode(BOOT_PIN, INPUT_PULLUP);

  drd = new DoubleResetDetector(DRD_TIMEOUT, DRD_ADDRESS);
  bool doubleReset = drd->detectDoubleReset();

  settings.begin();
  display.begin();
  display.setCalibration(settings.cal);
  timeManager.begin(settings.tzMinutes);

  net.onPhoneTimezone = setTimezone;
  net.onPhoneConnect = [] { ui.showConnecting(net.targetSsid(), net.targetPass()); };
  net.begin();

  if (doubleReset) {
    enterSetup(false);
  } else if (!settings.hasWifi()) {
    enterSetup(true);
  } else {
    net.connectSaved();
    enterWaiting();
  }
}

static void loopWaiting(NetResult result) {
  if (timeManager.valid()) {
    enterClock();
  } else if (result == NetResult::Failed) {
    enterSetup(true);
  } else if (net.connected() && !waitingForTimeShown) {
    waitingForTimeShown = true;
    display.showMessage("WiFi connected", "Getting the time...");
  }
}

static void nextPage() {
  pageShownAt = millis();
  shownSecond = 0;
  switch (page) {
    case Page::Clock:
      page = Page::Date;
      display.showDate(timeManager.now());
      break;
    case Page::Date:
      page = Page::Christmas;
      display.showCountdown("Time to Christmas", "Merry Christmas!", TFT_GREEN);
      break;
    case Page::Christmas:
      page = Page::NewYear;
      display.showCountdown("Time to New Year", "Happy New Year!", TFT_GOLD);
      break;
    case Page::NewYear:
      enterClock();
      break;
  }
}

static void loopClock() {
  int x, y;
  if (tap.update(display.readTouch(x, y), millis())) nextPage();

  uint32_t stay = page == Page::Date ? DATE_SCREEN_MS : COUNTDOWN_SCREEN_MS;
  if (page != Page::Clock && millis() - pageShownAt >= stay) enterClock();

  uint32_t second = timeManager.localEpoch();
  if (second == shownSecond) return;
  shownSecond = second;
  switch (page) {
    case Page::Clock: {
      DateTime t = timeManager.now();
      display.updateTime(t.hour, t.minute);
      display.updateColon(second % 2);
      break;
    }
    case Page::Christmas: display.updateCountdown(secondsUntil(second, 12, 25)); break;
    case Page::NewYear: display.updateCountdown(secondsUntil(second, 1, 1)); break;
    case Page::Date: break;
  }
}

static void loopSetup(NetResult result) {
  // Retry the saved network only while nobody is using either way in.
  net.autoRetry = setupOpenedItself && ui.idleMs() > UNTOUCHED_MS && !net.phoneJoined();

  static std::vector<NetInfo> found;
  if (net.takeScan(found)) ui.setNetworks(found);

  if (result == NetResult::Connected && (net.tryingNew() || setupOpenedItself)) {
    ui.showConnected();
    closeSetupAt = millis() + CONNECTED_SCREEN_MS;
  } else if (result == NetResult::Failed && net.tryingNew()) {
    ui.showFailure(net.failureText());
  }
  ui.loop();
  if (leaving || (closeSetupAt && int32_t(millis() - closeSetupAt) >= 0)) finishSetup();
}

// Keeps a recent date to start the date picker from after a power cut.
static void rememberDate() {
  if (!timeManager.valid()) return;
  uint32_t local = timeManager.localEpoch();
  if (local / 86400 != settings.lastLocal / 86400) settings.saveLastLocal(local);
}

void loop() {
  drd->loop();
  net.loop();
  timeManager.loop(net.connected());
  rememberDate();

  bool held = bootHold.update(digitalRead(BOOT_PIN) == LOW, millis());
  if (held) {
    if (mode == Mode::Setup) ui.startCalibration();
    else enterSetup(false);
  } else if (mode != Mode::Setup) {
    display.drawHoldProgress(bootHold.progress(millis()));
  }

  NetResult result = net.takeResult();
  if (mode == Mode::Waiting) loopWaiting(result);
  else if (mode == Mode::Clock) loopClock();
  else loopSetup(result);
  delay(2);
}
