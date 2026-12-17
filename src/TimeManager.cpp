#include "TimeManager.h"
#include <esp_sntp.h>
#include <sys/time.h>

// Set by the network task when an answer arrives, read by loop().
static volatile bool synced = false;

// Runs in the background: asks at once, then hourly, and retries by itself.
static void startSync() {
  sntp_set_time_sync_notification_cb([](struct timeval*) { synced = true; });
  configTime(0, 0, "pool.ntp.org", "time.google.com");
}

void TimeManager::loop(bool online) {
  keeper.tick(millis());
  // The built-in retry waits 15 s or more, too long while there is no time to show.
  bool waiting = !keeper.valid() && millis() - askedAt >= 3000;
  if (online && (!wasOnline || waiting)) {
    askedAt = millis();
    startSync();
  }
  wasOnline = online;

  if (!synced) return;
  synced = false;
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  bool ok = plausibleEpoch(tv.tv_sec);
  if (ok) keeper.setUtc(tv.tv_sec, millis(), tv.tv_usec / 1000);
  Serial.printf("NTP sync %s\n", ok ? "ok" : "rejected");
}

void TimeManager::setManual(const DateTime& t) {
  keeper.setManualLocal(toEpoch(t), millis());
  if (wasOnline) startSync();  // Internet time wins as soon as it can be had
}
