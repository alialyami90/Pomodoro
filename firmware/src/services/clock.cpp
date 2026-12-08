#include "clock.h"

#include <Arduino.h>
#include <Preferences.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "board/rtc.h"

namespace services {

namespace {

Preferences prefs;  // own namespace "clock": tz and name
int64_t utcBase = -1;
uint32_t utcBaseMs = 0;
bool valid = false;
char zoneName[40] = "";

uint32_t retryAtMs = 0;  // after a failed RTC read: next try (review F20)
bool retrying = false;

int64_t utcNow() {
  const bool due = utcBase < 0 || millis() - utcBaseMs > 3600u * 1000u;
  if (due && (!retrying || static_cast<int32_t>(millis() - retryAtMs) >= 0)) {
    const int64_t t = board::rtcRead();
    retrying = t < 0;
    retryAtMs = millis() + 60000u;  // a failed read is tried again in a minute, not on every call
    if (t >= 0) {
      utcBase = t;
      utcBaseMs = millis();
      valid = true;
    } else if (utcBase < 0) {
      // Never set: run from 2026-01-01 10:00 so the timer works. Nothing is
      // recorded until the clock is valid (App checks clockValid()).
      utcBase = core::localFromCivil(2026, 1, 1, 10, 0);
      utcBaseMs = millis();
    }
  }
  return utcBase + static_cast<int64_t>((millis() - utcBaseMs) / 1000u);
}

void applyZone(const char* posix) {
  setenv("TZ", (posix && *posix) ? posix : "UTC0", 1);
  tzset();
}

}  // namespace

void clockBegin() {
  prefs.begin("clock", false);
  char tz[64] = "";
  prefs.getString("tz", tz, sizeof(tz));
  prefs.getString("name", zoneName, sizeof(zoneName));
  applyZone(tz);
  utcNow();
}

core::LocalTime clockLocalNow() {
  const time_t t = static_cast<time_t>(utcNow());
  struct tm lt;
  localtime_r(&t, &lt);
  return core::localFromCivil(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, lt.tm_hour, lt.tm_min, lt.tm_sec);
}

bool clockValid() {
  utcNow();
  return valid;
}

void clockSetZone(const char* posix, const char* name) {
  prefs.putString("tz", posix ? posix : "");
  prefs.putString("name", name ? name : "");
  strncpy(zoneName, name ? name : "", sizeof(zoneName) - 1);
  zoneName[sizeof(zoneName) - 1] = 0;
  applyZone(posix);
}

const char* clockZoneName() { return zoneName; }

void clockRestoreZone() {
  char tz[64] = "";
  prefs.getString("tz", tz, sizeof(tz));
  applyZone(tz);
}

int64_t clockUtcNow() { return utcNow(); }

void clockSetUtc(int64_t utcSeconds) {
  board::rtcWrite(utcSeconds);
  utcBase = utcSeconds;
  utcBaseMs = millis();
  valid = true;
}

}  // namespace services
