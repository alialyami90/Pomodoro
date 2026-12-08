// Capacitive touch. V1 boards use a CST328, V2 boards a CST3530; the chip is
// probed at boot. Coordinates come back in landscape screen space (320x240).
#pragma once
#include <stdint.h>

namespace board {

enum class TouchChip : uint8_t { None, Cst328, Cst3530 };

TouchChip touchBegin();
// True while a finger is down; x, y in landscape screen pixels.
bool touchRead(int16_t& x, int16_t& y);
// Read the chip on the next touchRead() even without an INT edge (after a
// light-sleep wake, where the edge that woke us was used up).
void touchKick();

}  // namespace board
