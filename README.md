# 🕰️ Nixie Clock for ESP32 CYD

A retro Nixie tube clock for the ESP32 "Cheap Yellow Display" (CYD). It sets itself from the internet, or by hand when
there is no WiFi, and everything is configured on its own touchscreen or from a phone.

![Clock, countdown and setup screens](pics/screens.png)

*Screen previews rendered on a PC from the firmware's own graphics and fonts.*

---

## ✨ Features

- 🎨 **Nixie tube digits** with a blinking colon
- 📡 **Internet time** - Synced every hour; the minute changes within a fraction of a second of the real one
- 🗓️ **Manual date and time** - Works without WiFi
- 👆 **Touchscreen setup** - Icon menus and an on-screen keyboard with letters, numbers and symbols
- 📱 **Phone setup** - Open at the same time through the `NixieClock-AP` page
- 🌍 **Timezones** from GMT-12 to GMT+14, saved permanently (default GMT-5, Bogotá)
- 🎄 **Date, Christmas and New Year countdowns** - One tap away
- 🛡️ **Safe WiFi changes** - A wrong password or Cancel never loses the working network

---

## 🛠️ Hardware

An **ESP32-2432S028** (CYD, 2.8" 320x240 resistive touch), a USB data cable and a good 5 V supply.

These boards come with one of two display chips, so there are two firmware files:

| Firmware | Display chip | Usual board | Status |
|---|---|---|---|
| `cyd2usb` | ST7789 | Two USB ports, and some with one | ✅ Tested on a one-USB board |
| `cyd` | ILI9341 | One USB port | Builds, not yet tested on an ILI9341 board |

Start with the one for your board. **If the background is white and the digits are blue, install the other one.** Trying
the wrong one does no harm.

---

## ⚡ Install from a website (no software needed)

Use **Chrome or Edge on a computer**. Firefox support varies and Safari does not work.

1. Download the `.bin` file for your board from the [latest release](https://github.com/reyco2000/Nixie-Clock-CYD/releases/latest).
2. Connect the clock to the computer with a USB **data** cable, directly rather than through a hub.
3. Open <https://espressif.github.io/esptool-js/>.
4. Under **Program**, choose baud rate **460800** and click **Connect**. Pick the port named *USB Serial* or *CH340*.
5. Set **Flash Address** to `0x0` and choose the `.bin` file.
6. Click **Program** and wait until it reaches 100%.
7. Press the reset button on the clock, or unplug it and plug it back in. Setup opens by itself.

Installing this way **erases the saved WiFi and settings**, so the clock has to be set up again.

| Problem | Try |
|---|---|
| No port in the list | Another cable (many only charge), or install the CH340 USB driver |
| "Failed to connect" | Hold BOOT, click Connect, and release BOOT once connected |
| Stops partway | Baud rate 115200, a shorter cable, a different USB port |
| White background, blue digits | Install the other firmware file |
| Flicker or brief dimming | Another power supply or cable |

---

## 📦 Build from source

The project uses [PlatformIO](https://platformio.org/). Libraries, display settings and the ESP32 core (2.0.17) are
set in `platformio.ini` and downloaded automatically. The Arduino IDE is no longer supported.

```bash
git clone https://github.com/reyco2000/Nixie-Clock-CYD.git
cd Nixie-Clock-CYD
pio run -e cyd2usb -t upload    # ST7789 display
pio run -e cyd -t upload        # ILI9341 display
pio test -e native              # logic tests, run on the PC
tools/make_release.sh v1.0      # builds the release .bin files into dist/
```

Building from source keeps the saved settings when updating.

---

## 🚀 Usage

Tap the screen to step through the pages:

| Page | Goes back to the clock after |
|---|---|
| Clock | - |
| Date | 15 seconds |
| Time to Christmas | 60 seconds |
| Time to New Year | 60 seconds, or another tap |

### Setup

Open it by holding BOOT for 5 seconds while the clock is running, or by pressing reset twice within 10 seconds.
It also opens by itself when there is no WiFi and no valid time. Do not hold BOOT while powering on or resetting:
that puts the ESP32 in firmware-upload mode.

| Button | What it does |
|---|---|
| WiFi | Choose a network, or type a hidden one, and enter its password |
| Date & time | Set the clock by hand, without WiFi |
| Timezone | GMT-12 to GMT+14 (fixed offset, no automatic daylight saving) |
| Calibrate touch | Tap two crosses. Holding BOOT for 5 seconds inside setup also starts this |
| X | Cancel and go back to the previous WiFi. Hidden until there is a WiFi or a time to go back to |

**By phone:** while setup is open, join the WiFi network `NixieClock-AP` and open <http://192.168.4.1>. It offers WiFi and
timezone. Whichever connects first, phone or touchscreen, finishes setup.

**Good to know**

- A new WiFi login replaces the saved one only after it has connected.
- Internet time replaces manual time whenever WiFi is available, and is refreshed every hour.
- The board has no battery-backed clock, so manual time is lost when power is cut.
- If WiFi drops, the clock keeps running and reconnects in the background.

---

## 📝 License

This project is open source and available under the MIT License.

---

## 🤝 Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

1. Fork the repository
2. Create your feature branch (`git checkout -b feature/AmazingFeature`)
3. Commit your changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

---

## 📧 Contact

For questions or suggestions, please open an issue on GitHub.

---

## 🙏 Credits

- **Reinaldo Torres** ([@reyco2000](https://github.com/reyco2000)) - creator and author of Nixie Clock CYD
- **Bodmer** for the excellent TFT_eSPI library
- **LVGL** and **WiFiManager** (tzapu)
- The ESP32 community for continuous support and resources
- Anthropic **Claude Code** for development help and debugging
