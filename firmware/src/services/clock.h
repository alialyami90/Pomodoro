// Wall clock: UTC from the PCF85063 RTC, local time through the POSIX time zone
// string (newlib's localtime_r), set by NTP when Wi-Fi is configured.
#pragma once
#include <stdint.h>

#include "core/civil.h"

namespace services {

// Reads the RTC and applies the stored time zone. Call after storage is up.
void clockBegin();
// Local time (see core::LocalTime). Counts with millis() between RTC reads.
core::LocalTime clockLocalNow();
// False until the RTC holds a real time.
bool clockValid();
// POSIX TZ, e.g. "CET-1CEST,M3.5.0,M10.5.0/3", plus a display name ("Europe/Berlin").
void clockSetZone(const char* posix, const char* name);
const char* clockZoneName();
// Re-apply the saved zone (configTime() replaces TZ with UTC).
void clockRestoreZone();
// UTC seconds now (meaningful only when clockValid()).
int64_t clockUtcNow();
// After NTP: write UTC to the RTC and restart counting from it.
void clockSetUtc(int64_t utcSeconds);

}  // namespace services
