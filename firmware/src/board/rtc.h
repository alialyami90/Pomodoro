// PCF85063 real-time clock on the shared I2C bus. Holds UTC; local time comes
// from the POSIX time zone (services/clock), so DST changes need no network.
#pragma once
#include <stdint.h>

namespace board {

bool rtcBegin();
// UTC seconds since 1970, or -1 if the clock was never set (oscillator stop
// flag), the read failed, or the registers hold no plausible date (bad BCD,
// out-of-range fields, or earlier than 2026).
int64_t rtcRead();
bool rtcWrite(int64_t utcSeconds);

}  // namespace board
