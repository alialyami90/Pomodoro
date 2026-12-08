// Battery power latch, PWR key and battery voltage (review F1).
// Pins and polarity are in board.h. Without powerBegin() the board switches
// off on battery as soon as the PWR key is released.
#pragma once
#include <stdint.h>

namespace board {

// Call first in setup(): drives BAT_Control high and holds it there, also
// through sleep, so battery power stays on.
void powerBegin();

// True while the PWR key is pressed.
bool powerKeyDown();

// Battery voltage in millivolts (averaged), or -1 if the ADC read failed.
// On USB with no battery this reads the charger output.
int batteryMillivolts();

// Light sleep for up to `ms` (review F2). RAM, millis() and the battery latch
// are kept. Wakes early on the lid pin changing from `lidClosedNow`, and on
// the touch INT pin when `touchWakes`, and on the PWR key. Returns true if a
// pin woke it.
bool powerLightSleep(uint32_t ms, bool lidClosedNow, bool touchWakes);

// True while a USB host is connected: light sleep would drop the serial log.
bool powerUsbConnected();

// Cut battery power. Returns only if the board is still powered, which is
// the case on USB: then it deep-sleeps until the PWR key is pressed again.
[[noreturn]] void powerOff();

}  // namespace board
