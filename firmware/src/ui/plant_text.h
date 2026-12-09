// Words about each plant shown on New plant (and later the Plant card).
// Names, Latin names and rule words come from the asset table; the line of
// fun and the tier word are kept here.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace ui {

// "Patience fern": the common name with its first letter in capitals.
void plantName(char* out, size_t cap, uint8_t species);
// "PATIENCE FERN".
void plantNameCaps(char* out, size_t cap, uint8_t species);
// "FEAT · 7-DAY STREAK": the tier and the rule word.
void plantHow(char* out, size_t cap, uint8_t species);
// The hint word of a plant not found yet: "ANY SESSION", "MORNINGS", "7-DAY STREAK".
void plantHint(char* out, size_t cap, uint8_t species);
// One line of fun, at most two lines of fr_r_13 in the 160 px column.
const char* plantNote(uint8_t species);

}  // namespace ui
