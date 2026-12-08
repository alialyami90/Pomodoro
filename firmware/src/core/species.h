// The nine herbarium species and the rule that picks the next one.
#pragma once
#include <stdint.h>

namespace core {

enum class Species : uint8_t {
  FocusFlower = 0,  // Pomodorus focalis
  PatienceFern,     // Filix patientia
  StudyLeaf,        // Monstera studiosa
  ShortBreakDaisy,  // Bellis brevis
  MorningTulip,     // Tulipa matutina   - only plates started before 11 AM
  QuietLavender,    // Lavandula quieta  - only plates started at/after 6 PM
  MemoryGinkgo,     // Ginkgo memoria    - unlocked by 30 finished plates
  CatTail,          // Typha felina      - unlocked by 100 finished plates
  Catnip,           // Nepeta cataria    - unlocked by a 7-day streak
  Count
};

constexpr uint8_t kSpeciesCount = static_cast<uint8_t>(Species::Count);
constexpr uint8_t kNoSpecies = 0xFF;
// Room in the flash format and the found mask: up to 32 species (review F30),
// so adding species later needs no new flash format.
constexpr uint8_t kSpeciesCap = 32;
static_assert(kSpeciesCount <= kSpeciesCap, "more species than the flash format holds");

struct SpeciesInfo {
  const char* latin;
  const char* common;
  const char* rule;  // shown on locked cards in the collection
  bool rare;
};

const SpeciesInfo& speciesInfo(Species s);

constexpr int kTulipBeforeHour = 11;
constexpr int kLavenderFromHour = 18;
constexpr uint16_t kGinkgoPlates = 30;
constexpr uint16_t kCatTailPlates = 100;
constexpr uint16_t kCatnipStreak = 7;

struct PickContext {
  int hour;                 // local clock hour the plate starts (0..23)
  int dayEndHour;           // day boundary (settings), so 1 AM still counts as evening
  uint32_t finishedTotal;   // finished plates before this one
  uint16_t streak;          // current streak, not counting this plate
  uint32_t foundMask;       // bit i set = species i already pressed at least once
  uint8_t last;             // species of the previous plate, or kNoSpecies
};

// Morning: from the day boundary until 11 AM. Evening: from 6 PM until the day boundary.
bool isMorning(int hour, int dayEndHour);
bool isEvening(int hour, int dayEndHour);

// Simple deterministic RNG so the picker is testable. Seed from esp_random() on device.
struct Rng {
  uint32_t state;
  uint32_t next() {  // xorshift32
    uint32_t x = state ? state : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    state = x;
    return x;
  }
  uint32_t below(uint32_t n) { return n ? next() % n : 0; }
};

// True when the rare species' unlock rule is met in this context.
bool rareRuleMet(Species s, const PickContext& c);

// Pick the species for the plate that is about to start.
// - A rare species whose rule is already met (by finished plates before this
//   one) and that was never found is picked: "the very next plate".
// - Otherwise pick uniformly from the pool (commons, found rares, the tulip
//   before 11 AM, the lavender from 6 PM), never the same as last time.
Species pickSpecies(const PickContext& c, Rng& rng);

}  // namespace core
