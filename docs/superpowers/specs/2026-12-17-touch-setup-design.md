# Touch setup for the Nixie Clock: design

Date: 2026-12-17. Status: approved and built.

Changed after testing on the board: a tap shows the date for 15 seconds, NTPClient was replaced
by the ESP32's own SNTP. The owner's board has one USB port but an ST7789 display, so it uses the `cyd2usb` build.

## Intent

Today the clock can only be set up from a phone, and it is useless without WiFi.
After this change it can be set up on its own screen or from a phone, and it can
run on a manually entered date and time when there is no WiFi.

**Asked for by the owner**

- On-screen keyboard (OSK), English letters, numbers and symbols.
- Phone portal open at the same time; either one is valid.
- Setup opens when BOOT is held for more than 5 seconds.
- Setup can be cancelled, going back to the previous configuration.
- Manual date and time for when there is no WiFi.
- LVGL for the interface, with buttons and icons rather than plain text.
- PlatformIO; newer libraries where needed.

**Not included:** daylight saving rules, date/time entry from the phone, fixed IP
addresses, 12-hour display, battery-backed clock module, changes to the Nixie digits.

**Would count as failure:** Cancel or a mistyped password losing the working WiFi
login; the clock stopping or restarting because WiFi is down.

## Approaches considered

| | Trade-off |
|---|---|
| A. Hand-drawn keyboard, keep WiFiManager | Smallest change; every screen built by hand |
| **B. LVGL screens, keep WiFiManager (chosen by owner)** | Ready-made keyboard, lists, icons; larger firmware |
| C. Hand-drawn keyboard, own phone page | Most control; rewrites working network code |

## Screens (320x240, dark background, amber accents)

```
 HOME                              WIFI LIST
+------------------------------+  +------------------------------+
| (gear) Setup        [X]      |  | [<]  Choose network  [scan]  |
| +------------+ +-----------+ |  | (wifi) HomeNet        (lock) |
| |   (wifi)   | |  (clock)  | |  | (wifi) Cafe                  |
| |    WiFi    | |Date & time| |  | (wifi) Neighbour      (lock) |
| +------------+ +-----------+ |  | (+)    Other network...      |
| +------------+ +-----------+ |  +------------------------------+
| |  (globe)   | |  (touch)  | |
| |  Timezone  | | Calibrate | |   PASSWORD
| +------------+ +-----------+ |  +------------------------------+
| (phone) Join NixieClock-AP   |  | [<] HomeNet                  |
|         192.168.4.1          |  | [ ********       ] (eye)     |
+------------------------------+  | q w e r t y u i o p          |
                                  |  a s d f g h j k l           |
 DATE & TIME                      | ABC z x c v b n m  (del)     |
+------------------------------+  | 1#  [   space   ]  (ok)      |
| [<]  Date & time      [OK]   |  +------------------------------+
|  Year    Month   Day         |
|  2026     Dec     17         |   CONNECTING: spinner, then a
|  Hour    Minute              |   tick, or the reason it failed
|   14      35     (rollers)   |   and [Try again]
+------------------------------+
```

- "Other network..." types a hidden network name on the same keyboard.
- The keyboard covers all printable ASCII, so any normal WPA password can be typed.
- Day choices follow the month and leap year. Timezone is a roller from GMT-12 to
  GMT+14, including half-hour and 45-minute zones.

## Behaviour

**Opening setup**

- BOOT held 5 seconds while the clock runs. A progress bar shows from second 1;
  letting go early does nothing. (Holding BOOT during power-on or reset puts the
  ESP32 in firmware-upload mode; this is fixed in hardware.)
- Double reset within 10 seconds, as today.
- Automatically at boot when there is no saved WiFi, or it fails for 20 seconds and
  no valid time is available.

**While open**

- `NixieClock-AP` and its page run in the background with the touchscreen live.
- The first successful connection wins, from either side, and closes setup.
- While one side is connecting, the other waits. The phone may briefly lose the AP
  because the ESP32 radio must follow the router's channel.
- If setup opened by itself because saved WiFi failed, and nobody is using it, the
  saved network is retried every 30 seconds. After a power cut the clock therefore
  recovers when the router returns.

**Saving and cancelling**

- The clock keeps its own saved copy of network name, password and timezone. It is
  written only after a connection succeeds. A failed attempt from screen or phone
  never replaces it.
- A failed password returns to the keyboard with the text still there.
- Cancel (X) closes the AP, reconnects to the saved network and returns to the clock.
  Timezone and manual time confirmed with OK before cancelling stay saved.
- On a new device with no WiFi and no time, X is hidden: there is nothing to go back to.
- On first run the WiFi login saved by the current firmware is imported.
- The password is stored unencrypted in flash, as it already is today.

**Time**

- Manual time starts the clock at once, with no WiFi. Internet time replaces it
  whenever WiFi connects.
- Manual time is lost on power loss because the board has no battery-backed clock.
  If WiFi is also missing, setup opens with the last saved date filled in.
- Timezone is saved permanently and applies immediately.

**Touch**

- Standard CYD calibration until the owner calibrates; the result is saved.
- Holding BOOT 5 seconds inside setup starts calibration, in case touch is too far
  off to press the button.

## Existing bugs this has to fix

- Timezone is lost on every reboot and missing from the first-boot portal.
- A failed NTP sync is accepted as valid and can set a wrong time.
- Losing WiFi blanks the screen, blocks the clock and can restart it. It should keep
  running and reconnect in the background.

## Structure

PlatformIO project; sources move to `src/`, and `NixieClockCYD.ino` becomes
`src/main.cpp`. The Arduino IDE is no longer the supported build.

| Unit | Job |
|---|---|
| `Settings` | Load/save WiFi, timezone, calibration, last date (ESP32 Preferences) |
| `NetworkManager` | Connect, retry, scan, background portal, commit or roll back |
| `SetupUI` | LVGL screens; reports choices, does no networking |
| `BootButton` | Long-press detection on GPIO 0 |
| `TimeManager` | Time from NTP or manual entry, with a "time is valid" state |
| `DisplayManager` | Nixie clock and date view; shares screen and touch with LVGL |

`main.cpp` switches between Clock and Setup. Only the active mode draws.

- Platform `espressif32@6.12.0` (Arduino core 2.0.17, already installed).
- TFT_eSPI 2.5.43, WiFiManager 2.0.17, NTPClient 3.2.1,
  ESP_DoubleResetDetector 1.3.2, XPT2046_Bitbang_Slim 2.0.0. All current releases.
- LVGL 9.x at an exact version. 9.6.1 came out one day ago, so prefer the previous
  stable 9.x unless it is needed.
- `huge_app` partition layout (about 3 MB for the app). The saved-settings area does
  not move.
- Display settings live in `platformio.ini`, not in the library folder. Two builds:
  `cyd` (ILI9341) and `cyd2usb` (ST7789), since CYD boards ship with either.

## Checking it

- Tests on the PC: date conversion, leap years, timezone offsets, invalid NTP,
  long-press timing, commit/rollback decisions.
- Both firmware builds compile and fit, with free memory measured during setup.
- On the board: both setup paths, wrong password, cancel, hidden network, router off
  at boot, WiFi lost while running, manual time, calibration.

## Left to the builder

Colours, spacing, animation, LVGL buffer sizes, exact wording of messages.
