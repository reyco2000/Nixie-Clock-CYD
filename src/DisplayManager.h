#ifndef DISPLAYMANAGER_H
#define DISPLAYMANAGER_H

#include <TFT_eSPI.h>
#include <XPT2046_Bitbang.h>
#include "core/ClockMath.h"
#include "core/TouchMap.h"
#include "nixiefont.h"

class DisplayManager {
  public:
    DisplayManager();

    void begin();
    void updateTime(int hours, int minutes);
    void updateColon(bool visible);
    void clear();
    void forceRedraw();
    void showDate(const DateTime& t);
    void showCountdown(const char* title, const char* greeting, uint16_t color);
    void updateCountdown(uint32_t secondsLeft);

    void showClock();  // Leave any other screen and redraw everything
    void showMessage(const char* title, const char* detail);
    void drawHoldProgress(float fraction);

    void setCalibration(const TouchCal& newCal) { cal = newCal; }
    bool readRawTouch(int& x, int& y);
    bool readTouch(int& x, int& y);

    TFT_eSPI* getTFT();

  private:
    TFT_eSPI tft;
    XPT2046_Bitbang* touchscreen;

    TouchCal cal = DEFAULT_TOUCH_CAL;
    int progressWidth = 0;

    const unsigned char* nixieFont[12] = {
      numero_0, numero_1, numero_2, numero_3, numero_4,
      numero_5, numero_6, numero_7, numero_8, numero_9,
      punto, dospuntos
    };

    // Screen layout constants
    static const uint16_t SCREEN_WIDTH = 320;
    static const uint16_t SCREEN_HEIGHT = 240;
    static const uint8_t DIGIT_WIDTH = 64;
    static const uint8_t DIGIT_HEIGHT = 106;
    static const uint8_t Y_POSITION = (SCREEN_HEIGHT - DIGIT_HEIGHT) / 2;

    // Digit positions
    static const uint16_t POS_HOUR_1 = 0;
    static const uint16_t POS_HOUR_2 = 64;
    static const uint16_t POS_COLON = 128;
    static const uint16_t POS_MIN_1 = 192;
    static const uint16_t POS_MIN_2 = 256;

    // Last displayed values to avoid unnecessary redraws
    int lastHour;
    int lastMinute;

    const char* countdownGreeting = "";
    uint16_t countdownColor = 0;
    int lastDays = -1;

    void drawDigit(uint16_t x, uint8_t digit);
    void drawColon(bool visible);
};

#endif
