#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct DateTime {
  int year, month, day, hour, minute, second;
  int weekday;  // 0 = Sunday
};

inline bool isLeapYear(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

inline int daysInMonth(int year, int month) {
  static const uint8_t DAYS[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return month == 2 && isLeapYear(year) ? 29 : DAYS[month - 1];
}

inline uint32_t toEpoch(const DateTime& t) {
  uint32_t days = 0;
  for (int y = 1970; y < t.year; y++) days += isLeapYear(y) ? 366 : 365;
  for (int m = 1; m < t.month; m++) days += daysInMonth(t.year, m);
  days += t.day - 1;
  return days * 86400UL + t.hour * 3600UL + t.minute * 60UL + t.second;
}

inline DateTime fromEpoch(uint32_t epoch) {
  DateTime t;
  uint32_t days = epoch / 86400UL;
  uint32_t secs = epoch % 86400UL;
  t.weekday = (days + 4) % 7;
  t.hour = secs / 3600;
  t.minute = secs % 3600 / 60;
  t.second = secs % 60;
  t.year = 1970;
  while (days >= (isLeapYear(t.year) ? 366u : 365u)) days -= isLeapYear(t.year++) ? 366 : 365;
  t.month = 1;
  while (days >= (uint32_t)daysInMonth(t.year, t.month)) days -= daysInMonth(t.year, t.month++);
  t.day = days + 1;
  return t;
}

// Seconds until the next midnight that starts the given date; 0 all through that day.
inline uint32_t secondsUntil(uint32_t localEpoch, int month, int day) {
  DateTime t = fromEpoch(localEpoch);
  if (t.month == month && t.day == day) return 0;
  bool passed = t.month > month || (t.month == month && t.day > day);
  DateTime target = {t.year + (passed ? 1 : 0), month, day, 0, 0, 0, 0};
  return toEpoch(target) - localEpoch;
}

// A failed NTP exchange yields an epoch near 1970 or 1900.
inline bool plausibleEpoch(uint32_t epoch) { return epoch >= 1704067200UL; }

static const int16_t TIMEZONES[] = {
    -720, -660, -600, -570, -540, -480, -420, -360, -300, -240, -210, -180, -120,
    -60,  0,    60,   120,  180,  210,  240,  270,  300,  330,  345,  360,  390,
    420,  480,  525,  540,  570,  600,  630,  660,  720,  765,  780,  840};
static const int TIMEZONE_COUNT = sizeof(TIMEZONES) / sizeof(TIMEZONES[0]);

inline int timezoneIndex(int minutes) {
  for (int i = 0; i < TIMEZONE_COUNT; i++)
    if (TIMEZONES[i] == minutes) return i;
  return -1;
}

inline void formatTimezone(int minutes, char* out, size_t n) {
  int a = abs(minutes);
  if (a == 0) snprintf(out, n, "GMT");
  else if (a % 60) snprintf(out, n, "GMT%c%d:%02d", minutes < 0 ? '-' : '+', a / 60, a % 60);
  else snprintf(out, n, "GMT%c%d", minutes < 0 ? '-' : '+', a / 60);
}
