// PCF85063 real-time clock on the shared I2C bus. Holds local time.
#pragma once
#include <stdint.h>

namespace board {

bool rtcBegin();
// Local seconds since 1970, or -1 if the clock was never set (oscillator stop flag).
int64_t rtcRead();
bool rtcWrite(int64_t localSeconds);

}  // namespace board
