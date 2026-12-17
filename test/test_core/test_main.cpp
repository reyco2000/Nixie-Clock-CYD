#include <string.h>
#include <unity.h>
#include "core/ClockMath.h"
#include "core/ConnectAttempt.h"
#include "core/LongPress.h"
#include "core/TapDetector.h"
#include "core/TimeKeeper.h"
#include "core/TouchMap.h"

void setUp() {}
void tearDown() {}

void test_days_in_month() {
  TEST_ASSERT_EQUAL(28, daysInMonth(2026, 2));
  TEST_ASSERT_EQUAL(29, daysInMonth(2028, 2));
  TEST_ASSERT_EQUAL(28, daysInMonth(2100, 2));
  TEST_ASSERT_EQUAL(29, daysInMonth(2000, 2));
  TEST_ASSERT_EQUAL(31, daysInMonth(2026, 12));
}

void test_epoch_known_value() {
  DateTime t = {2026, 12, 17, 14, 35, 9, 0};
  TEST_ASSERT_EQUAL_UINT32(1797518109UL, toEpoch(t));
  TEST_ASSERT_EQUAL(4, fromEpoch(1797518109UL).weekday);
}

void test_epoch_round_trip() {
  for (uint32_t e = 1704067200UL; e < 4102444800UL; e += 86399UL * 3) TEST_ASSERT_EQUAL_UINT32(e, toEpoch(fromEpoch(e)));
}

void test_bad_ntp_rejected() {
  TEST_ASSERT_FALSE(plausibleEpoch(0));
  TEST_ASSERT_FALSE(plausibleEpoch(86400UL));
  TEST_ASSERT_TRUE(plausibleEpoch(1797518109UL));
}

void test_timezones() {
  char s[12];
  formatTimezone(-300, s, sizeof s);
  TEST_ASSERT_EQUAL_STRING("GMT-5", s);
  formatTimezone(345, s, sizeof s);
  TEST_ASSERT_EQUAL_STRING("GMT+5:45", s);
  formatTimezone(-210, s, sizeof s);
  TEST_ASSERT_EQUAL_STRING("GMT-3:30", s);
  formatTimezone(0, s, sizeof s);
  TEST_ASSERT_EQUAL_STRING("GMT", s);
  TEST_ASSERT_EQUAL(-300, TIMEZONES[timezoneIndex(-300)]);
  TEST_ASSERT_EQUAL(-1, timezoneIndex(7));
  for (int i = 1; i < TIMEZONE_COUNT; i++) TEST_ASSERT_TRUE(TIMEZONES[i - 1] < TIMEZONES[i]);
}

void test_keeper_survives_millis_wrap() {
  TimeKeeper k;
  uint32_t ms = 0xFFFFFFFFUL - 2500;
  k.setUtc(1797518109UL, ms);
  for (int i = 0; i < 100; i++) k.tick(ms += 100);
  TEST_ASSERT_EQUAL_UINT32(1797518119UL, k.local());
}

void test_keeper_uses_fraction() {
  TimeKeeper k;
  k.setUtc(1797518109UL, 100, 900);
  k.tick(199);
  TEST_ASSERT_EQUAL_UINT32(1797518109UL, k.local());
  k.tick(200);
  TEST_ASSERT_EQUAL_UINT32(1797518110UL, k.local());
  k.tick(1199);
  TEST_ASSERT_EQUAL_UINT32(1797518110UL, k.local());
}

void test_keeper_invalid_until_set() {
  TimeKeeper k;
  k.tick(5000);
  TEST_ASSERT_FALSE(k.valid());
}

void test_timezone_change() {
  TimeKeeper k;
  k.setOffsetMinutes(-300);
  k.setManualLocal(1797518109UL, 0);
  TEST_ASSERT_EQUAL_UINT32(1797518109UL, k.local());
  k.setOffsetMinutes(330);
  TEST_ASSERT_EQUAL_UINT32(1797518109UL, k.local());
  k.setUtc(1797518109UL, 0);
  TEST_ASSERT_FALSE(k.manual());
  TEST_ASSERT_EQUAL_UINT32(1797518109UL + 330 * 60, k.local());
  k.setOffsetMinutes(-300);
  TEST_ASSERT_EQUAL_UINT32(1797518109UL - 300 * 60, k.local());
}

void test_long_press() {
  LongPress p(5000);
  TEST_ASSERT_FALSE(p.update(true, 100));
  TEST_ASSERT_EQUAL_FLOAT(0, p.progress(900));
  TEST_ASSERT_TRUE(p.progress(3100) > 0.5f);
  TEST_ASSERT_FALSE(p.update(true, 5099));
  TEST_ASSERT_TRUE(p.update(true, 5100));
  TEST_ASSERT_FALSE(p.update(true, 9000));
  p.update(false, 9100);
  TEST_ASSERT_FALSE(p.update(true, 9200));
  p.update(false, 14000);
  TEST_ASSERT_FALSE(p.update(true, 14300));
  TEST_ASSERT_TRUE(p.update(true, 19300));
}

void test_countdown() {
  // 17 Dec 2026 14:35:09
  TEST_ASSERT_EQUAL_UINT32(7 * 86400UL + 9 * 3600UL + 24 * 60 + 51, secondsUntil(1797518109UL, 12, 25));
  TEST_ASSERT_EQUAL_UINT32(14 * 86400UL + 9 * 3600UL + 24 * 60 + 51, secondsUntil(1797518109UL, 1, 1));
  uint32_t christmas = toEpoch({2026, 12, 25, 0, 0, 0, 0});
  TEST_ASSERT_EQUAL_UINT32(1, secondsUntil(christmas - 1, 12, 25));
  TEST_ASSERT_EQUAL_UINT32(0, secondsUntil(christmas, 12, 25));
  TEST_ASSERT_EQUAL_UINT32(0, secondsUntil(christmas + 86399, 12, 25));
  TEST_ASSERT_EQUAL_UINT32(364 * 86400UL, secondsUntil(christmas + 86400, 12, 25));
  uint32_t newYear = toEpoch({2027, 1, 1, 0, 0, 0, 0});
  TEST_ASSERT_EQUAL_UINT32(1, secondsUntil(newYear - 1, 1, 1));
  TEST_ASSERT_EQUAL_UINT32(0, secondsUntil(newYear, 1, 1));
  TEST_ASSERT_EQUAL_UINT32(365 * 86400UL, secondsUntil(toEpoch({2028, 1, 2, 0, 0, 0, 0}), 1, 1));
}

void test_tap() {
  TapDetector tap;
  TEST_ASSERT_TRUE(tap.update(true, 1000));
  TEST_ASSERT_FALSE(tap.update(true, 1010));
  TEST_ASSERT_FALSE(tap.update(false, 1020));
  TEST_ASSERT_FALSE(tap.update(true, 1100));
  TEST_ASSERT_FALSE(tap.update(false, 1300));
  TEST_ASSERT_TRUE(tap.update(true, 1301));
  tap.ignoreCurrent(5000);
  TEST_ASSERT_FALSE(tap.update(true, 5100));
}

void test_connect_attempt() {
  ConnectAttempt a(20000);
  TEST_ASSERT_TRUE(a.poll(true, 0) == AttemptState::Idle);
  a.start(1000);
  TEST_ASSERT_TRUE(a.poll(false, 20999) == AttemptState::Running);
  TEST_ASSERT_TRUE(a.poll(false, 21000) == AttemptState::Failed);
  TEST_ASSERT_TRUE(a.poll(false, 21001) == AttemptState::Idle);
  a.start(30000);
  TEST_ASSERT_TRUE(a.poll(true, 31000) == AttemptState::Succeeded);
  a.start(40000);
  a.cancel();
  TEST_ASSERT_TRUE(a.poll(true, 41000) == AttemptState::Idle);
}

void test_touch_edges() {
  TEST_ASSERT_EQUAL(0, mapAxis(100, 300, 3700, 320));
  TEST_ASSERT_EQUAL(319, mapAxis(4000, 300, 3700, 320));
  TEST_ASSERT_EQUAL(160, mapAxis(2000, 300, 3700, 320));
  TEST_ASSERT_EQUAL(0, mapAxis(4000, 3700, 300, 320));
}

void test_calibration() {
  int16_t lo, hi;
  TEST_ASSERT_TRUE(calibrateAxis(512, 3487, 20, 300, 320, lo, hi));
  TEST_ASSERT_INT_WITHIN(1, 20, mapAxis(512, lo, hi, 320));
  TEST_ASSERT_INT_WITHIN(1, 300, mapAxis(3487, lo, hi, 320));
  TEST_ASSERT_TRUE(calibrateAxis(3487, 512, 20, 300, 320, lo, hi));
  TEST_ASSERT_INT_WITHIN(1, 20, mapAxis(3487, lo, hi, 320));
  TEST_ASSERT_FALSE(calibrateAxis(2000, 2050, 20, 300, 320, lo, hi));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_days_in_month);
  RUN_TEST(test_epoch_known_value);
  RUN_TEST(test_epoch_round_trip);
  RUN_TEST(test_bad_ntp_rejected);
  RUN_TEST(test_timezones);
  RUN_TEST(test_keeper_survives_millis_wrap);
  RUN_TEST(test_keeper_uses_fraction);
  RUN_TEST(test_keeper_invalid_until_set);
  RUN_TEST(test_timezone_change);
  RUN_TEST(test_long_press);
  RUN_TEST(test_countdown);
  RUN_TEST(test_tap);
  RUN_TEST(test_connect_attempt);
  RUN_TEST(test_touch_edges);
  RUN_TEST(test_calibration);
  return UNITY_END();
}
