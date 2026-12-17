# Touch Setup Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Set the clock up on its own touchscreen or from a phone, with manual date/time when there is no WiFi.

**Architecture:** Hardware-free logic lives in `src/core/` and is tested on the PC. `NetManager` owns one connection routine used by both touchscreen and phone portal. `main.cpp` switches between Waiting, Clock and Setup; only the active mode draws.

**Tech Stack:** PlatformIO, Arduino-ESP32 2.0.17, LVGL 9.5.0, TFT_eSPI, WiFiManager, Unity.

**Spec:** `docs/superpowers/specs/2026-12-17-touch-setup-design.md`

**Execution:** native, in one session (owner said to start). Nothing is committed unless the owner asks.

## Global Constraints

- `espressif32@6.12.0`; `huge_app.csv`; builds `cyd` (ILI9341) and `cyd2usb` (ST7789).
- AP name `NixieClock-AP`, page at `192.168.4.1`. Default timezone GMT-5.
- BOOT hold 5 s; double reset 10 s; connect timeout 20 s; retry 30 s; NTP hourly.
- Saved WiFi is written only after a successful connection.
- No network wait may stop the clock display for more than about 1 s.

## Review Focus

1. Clock on manual time for over 49 days (`millis()` wraps): time keeps going.
2. 31 Jan changed to February in the date picker: day becomes 28 or 29.
3. Touch just outside the calibrated area: clamps to the nearest edge, never the opposite one.
4. Timezone changed while on manual time: the displayed time does not jump.
5. Calibration tapped twice in the same spot: rejected, old calibration kept.

## Task 1: Core logic

**Files:** `src/core/ClockMath.h`, `src/core/TimeKeeper.h`, `src/core/LongPress.h`, `src/core/ConnectAttempt.h`, `src/core/TouchMap.h`; test `test/test_core/test_main.cpp`

**Produces:**
- `int daysInMonth(int year, int month)`; `struct DateTime {int year, month, day, hour, minute, second, weekday;}`
- `uint32_t toEpoch(const DateTime&)`; `DateTime fromEpoch(uint32_t)`; `bool plausibleEpoch(uint32_t)` (2024 or later)
- `TIMEZONES[]` (minutes), `TIMEZONE_COUNT`, `int timezoneIndex(int minutes)`, `void formatTimezone(int minutes, char* out, size_t n)` giving `GMT-5`, `GMT+5:30`, `GMT`
- `TimeKeeper`: `tick(now)`, `setUtc(epoch, now)`, `setManualLocal(epoch, now)`, `setOffsetMinutes(m)`, `valid()`, `manual()`, `local()`
- `LongPress(holdMs)`: `bool update(bool down, uint32_t now)` true once per hold; `float progress(now)` 0 for the first second
- `ConnectAttempt(timeoutMs)`: `start(now)`, `cancel()`, `AttemptState poll(bool linkUp, uint32_t now)`
- `TouchCal`, `int mapAxis(int raw, int min, int max, int size)`, `bool calibrate(...)`

- [ ] Write tests: leap years, epoch round trip, weekday, `GMT+5:45`, invalid NTP, `millis()` wrap, timezone change on manual time, 4999 ms vs 5000 ms hold, one fire per hold, connect timeout, edge clamping, bad calibration
- [ ] Run `pio test -e native`: fails (headers missing)
- [ ] Implement; run again: all pass

## Task 2: Settings, time and network

**Files:** `src/Settings.{h,cpp}`, `src/TimeManager.{h,cpp}`, `src/NetManager.{h,cpp}`; delete `src/WiFiConfig.*`

**Produces:**
- `Settings`: `begin()`, public fields `ssid`, `pass`, `tzMinutes`, `cal`, `lastLocal`, and `saveWifi/saveTimezone/saveCalibration/saveLastLocal`
- `TimeManager`: `begin(tzMinutes)`, `loop(online)`, `now()`, `valid()`, `setManual(DateTime)`, `setTimezone(minutes)`
- `NetManager`: `begin()`, `loop()`, `connected()`, `busy()`, `connectSaved()`, `tryNew(ssid, pass)`, `takeResult()`, `failureText()`, `startPortal()`, `stopPortal()`, `phoneJoined()`, `startScan()`, `takeScan(vector<NetInfo>&)`, `autoRetry`

- [ ] Phone choice read in WiFiManager's pre-save callback and passed to `tryNew`
- [ ] Import the login saved by the old firmware once
- [ ] NTP failure keeps the current time and retries after 60 s (5 s if time is not valid)

## Task 3: Screens

**Files:** `src/SetupUI.{h,cpp}`; modify `src/DisplayManager.{h,cpp}`

**Produces:** `SetupUI::open/close/loop`, `showHome`, `setNetworks`, `showConnecting`, `showFailure`, `startCalibration`, and `SetupActions` callbacks.

- [ ] Home, network list, keyboard (all printable ASCII), connecting, date/time, timezone, calibration
- [ ] `DisplayManager`: `readTouch`, `readRawTouch`, `showMessage`, `drawHoldProgress`

## Task 4: Main loop, docs, verification

**Files:** `src/main.cpp`, `README.md`, `CLAUDE.md`

- [ ] Waiting/Clock/Setup switching, BOOT hold, double reset
- [ ] Both builds compile; flash and RAM reported
- [ ] Update README and CLAUDE.md
- [ ] On-board checklist from the spec
