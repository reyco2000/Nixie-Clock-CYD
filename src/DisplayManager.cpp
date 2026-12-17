#include "DisplayManager.h"
#include "datefont.h"
#include "messagefont.h"

// CYD Touchscreen pins
#define XPT2046_IRQ 36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK 25
#define XPT2046_CS 33

static const uint16_t DATE_COLOR = 0xFCA6;  // Warm orange to match the digits

DisplayManager::DisplayManager() {
  lastHour = -1;
  lastMinute = -1;
  touchscreen = nullptr;
}

void DisplayManager::begin() {
  tft.init();
  tft.setRotation(1);
  tft.setSwapBytes(true);
  tft.invertDisplay(false);
  tft.fillScreen(TFT_BLACK);

  // Initialize touchscreen
  touchscreen = new XPT2046_Bitbang(XPT2046_MOSI, XPT2046_MISO, XPT2046_CLK, XPT2046_CS);
  touchscreen->begin();
}

void DisplayManager::clear() {
  tft.fillScreen(TFT_BLACK);
}

void DisplayManager::forceRedraw() {
  lastHour = -1;
  lastMinute = -1;
}

void DisplayManager::drawDigit(uint16_t x, uint8_t digit) {
  if (digit < 10) {
    tft.pushImage(x, Y_POSITION, DIGIT_WIDTH, DIGIT_HEIGHT, (uint16_t*)nixieFont[digit]);
  }
}

void DisplayManager::drawColon(bool visible) {
  uint8_t symbol = visible ? 11 : 10;  // dospuntos : punto
  tft.pushImage(POS_COLON, Y_POSITION, DIGIT_WIDTH, DIGIT_HEIGHT, (uint16_t*)nixieFont[symbol]);
}

void DisplayManager::updateTime(int hours, int minutes) {
  // Only update hour digits if changed
  if (hours != lastHour) {
    drawDigit(POS_HOUR_1, hours / 10);
    drawDigit(POS_HOUR_2, hours % 10);
    lastHour = hours;
  }

  // Only update minute digits if changed
  if (minutes != lastMinute) {
    drawDigit(POS_MIN_1, minutes / 10);
    drawDigit(POS_MIN_2, minutes % 10);
    lastMinute = minutes;

    Serial.printf("Time: %02d:%02d\n", hours, minutes);
  }
}

void DisplayManager::updateColon(bool visible) {
  drawColon(visible);
}

TFT_eSPI* DisplayManager::getTFT() {
  return &tft;
}

bool DisplayManager::readRawTouch(int& x, int& y) {
  if (!touchscreen) return false;
  // A single reading can be electrical noise, so two in a row must agree.
  TouchPoint a = touchscreen->getTouch();
  if (a.zRaw == 0) return false;
  TouchPoint b = touchscreen->getTouch();
  if (b.zRaw == 0 || abs(a.xRaw - b.xRaw) > 200 || abs(a.yRaw - b.yRaw) > 200) return false;
  x = (a.xRaw + b.xRaw) / 2;
  y = (a.yRaw + b.yRaw) / 2;
  return true;
}

bool DisplayManager::readTouch(int& x, int& y) {
  if (!readRawTouch(x, y)) return false;
  x = mapAxis(x, cal.xMin, cal.xMax, SCREEN_WIDTH);
  y = mapAxis(y, cal.yMin, cal.yMax, SCREEN_HEIGHT);
  return true;
}

void DisplayManager::showClock() {
  progressWidth = 0;
  clear();
  forceRedraw();
}

void DisplayManager::showMessage(const char* title, const char* detail) {
  clear();
  progressWidth = 0;
  tft.loadFont(MESSAGE_FONT);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(DATE_COLOR, TFT_BLACK);
  tft.drawString(title, SCREEN_WIDTH / 2, 80);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(detail, SCREEN_WIDTH / 2, 115);
  tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
  tft.drawString("Setup: hold BOOT for 5 s", SCREEN_WIDTH / 2, 190);
  tft.unloadFont();
}

void DisplayManager::drawHoldProgress(float fraction) {
  int width = fraction * SCREEN_WIDTH;
  if (width == progressWidth) return;
  if (width < progressWidth) tft.fillRect(0, 230, SCREEN_WIDTH, 10, TFT_BLACK);
  tft.fillRect(0, 230, width, 10, TFT_ORANGE);
  progressWidth = width;
}

void DisplayManager::showDate(const DateTime& t) {
  static const char* const DAYS[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
  static const char* const MONTHS[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  char text[32];
  snprintf(text, sizeof text, "%s %d, %d", MONTHS[t.month - 1], t.day, t.year);

  clear();
  progressWidth = 0;
  tft.loadFont(DATE_FONT);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(DATE_COLOR, TFT_BLACK);
  tft.drawString(DAYS[t.weekday], SCREEN_WIDTH / 2, 90);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(text, SCREEN_WIDTH / 2, 150);
  tft.unloadFont();
}

void DisplayManager::showCountdown(const char* title, const char* greeting, uint16_t color) {
  countdownGreeting = greeting;
  countdownColor = color;
  lastDays = -1;
  progressWidth = 0;
  clear();
  tft.loadFont(MESSAGE_FONT);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(color, TFT_BLACK);
  tft.drawString(title, SCREEN_WIDTH / 2, 45);
  tft.unloadFont();
}

void DisplayManager::updateCountdown(uint32_t secondsLeft) {
  static const int GREETING = -2;
  int days = secondsLeft ? int(secondsLeft / 86400) : GREETING;
  if (days != lastDays) {
    lastDays = days;
    tft.fillRect(0, 75, SCREEN_WIDTH, 125, TFT_BLACK);
    char text[16];
    snprintf(text, sizeof text, days == 1 ? "%d day" : "%d days", days);
    tft.loadFont(days == GREETING ? MESSAGE_FONT : DATE_FONT);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(days == GREETING ? countdownGreeting : text, SCREEN_WIDTH / 2, days == GREETING ? 130 : 105);
    tft.unloadFont();
  }
  if (days == GREETING) return;

  // Drawn off-screen first so the changing seconds do not flicker.
  static const int DIGIT_W = 30, COLON_W = 16, WIDTH = 6 * DIGIT_W + 2 * COLON_W, HEIGHT = 44;
  TFT_eSprite strip(&tft);
  if (!strip.createSprite(WIDTH, HEIGHT)) return;
  char text[9];
  uint32_t s = secondsLeft % 86400;
  snprintf(text, sizeof text, "%02d:%02d:%02d", int(s / 3600), int(s / 60 % 60), int(s % 60));
  strip.fillSprite(TFT_BLACK);
  strip.loadFont(DATE_FONT);
  strip.setTextDatum(MC_DATUM);
  strip.setTextColor(countdownColor, TFT_BLACK);
  int x = 0;
  for (const char* c = text; *c; c++) {
    int w = *c == ':' ? COLON_W : DIGIT_W;
    char one[2] = {*c, 0};
    strip.drawString(one, x + w / 2, HEIGHT / 2);
    x += w;
  }
  strip.pushSprite((SCREEN_WIDTH - WIDTH) / 2, 138);
  strip.unloadFont();
}
