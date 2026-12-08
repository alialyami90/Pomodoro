// The 32 plants, their tiers and windows, and the rules that pick the next one
// (docs/ui-spec.md "Plants and collecting").
//
// The index is what a plate record stores; it matches the asset table
// (ui/assets/herb_species.h, generated) and never changes. The simulator
// checks that the rules below match the asset table's rule column.
#pragma once
#include <stdint.h>

#include "civil.h"

namespace core {

enum class Species : uint8_t {
  FocusFlower = 0,  // Pomodorus focalis
  PatienceFern,     // Filix patientia
  StudyLeaf,        // Monstera studiosa
  BreakDaisy,       // Bellis brevis
  MorningTulip,     // Tulipa matutina
  QuietLavender,    // Lavandula quieta
  MemoryGinkgo,     // Ginkgo memoria
  CatTail,          // Typha felina
  Catnip,           // Nepeta cataria
  Clover,           // Trifolium constans
  DeskIvy,          // Hedera lucerna
  MorningGlory,     // Ipomoea aurora
  NoonSunflower,    // Helianthus meridies
  Chamomile,        // Matricaria hora
  WeekendPoppy,     // Papaver otium
  CherryBlossom,    // Prunus vernalis
  Crocus,           // Crocus primus
  Strawberry,       // Fragaria aestas
  WaterLily,        // Nymphaea lenta
  Toadstool,        // Amanita autumnalis
  Maple,            // Acer ambra
  Snowdrop,         // Galanthus hiemalis
  Holly,            // Ilex brumalis
  Fiddlehead,       // Osmunda prima
  Bamboo,           // Bambusa constans
  Bonsai,           // Pinus parva
  Yarrow,           // Achillea mille
  SweetPea,         // Lathyrus dulcis
  RevivalFern,      // Pleopeltis rediviva
  Bluebell,         // Hyacinthoides longa
  Edelweiss,        // Leontopodium summa
  ForgetMeNot,      // Myosotis memor
  Count
};

constexpr uint8_t kSpeciesCount = static_cast<uint8_t>(Species::Count);
constexpr uint8_t kNoSpecies = 0xFF;
// The flash format and the found mask have room for exactly 32 (review F30).
constexpr uint8_t kSpeciesCap = 32;
static_assert(kSpeciesCount <= kSpeciesCap, "more species than the flash format holds");

constexpr uint8_t idOf(Species s) { return static_cast<uint8_t>(s); }

enum class Tier : uint8_t { Common, Hours, Seasons, Milestones, Feats };

// Same order and meaning as herb_rule_t in the asset table.
enum class Rule : uint8_t {
  Common = 0,
  BeforeHour,    // unused since the critique, kept so the numbers match
  AfterHour,     // unused
  TotalPlates,   // milestone: finished sessions in all reach value
  StreakDays,    // feat: a streak of value days
  HourWindow,    // sessions started in local hours [from, to): value = from * 100 + to, may wrap
  Weekend,       // Saturday or Sunday (4 AM rule)
  Season,        // three months from month value (3, 6, 9, 12)
  NoSkipRun,     // feat: value sessions in a row today, no break skipped
  ComebackDays,  // feat: the first session after value or more days without one
  LongFocus,     // feat: a finished focus of value minutes or more
  GoalDay,       // feat: the first day the daily goal is met
  DaysTotal,     // feat: sessions on value different days in all
};

struct PlantRule {
  Tier tier;
  Rule rule;
  uint16_t value;
};

const PlantRule& plantRule(uint8_t species);

// Window plants (hours, days, seasons): is the window open for a session
// starting at local time t? Plants without a window are always "open".
bool windowOpen(uint8_t species, LocalTime t, int dayEndHour);
// Hours the window spans, so the narrowest is tried first (spec).
uint16_t windowHours(uint8_t species);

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

// What the picker keeps between sessions (part of the Plants flash section).
constexpr uint8_t kQueueCap = 12;  // milestones + feats
struct PickState {
  uint8_t windowCount[kSpeciesCap];  // sessions in the plant's window while not found (for the guarantee)
  uint8_t queue[kQueueCap];          // milestones and feats met but not found yet, oldest first
  uint8_t queueLen;
};

struct PickInput {
  LocalTime start;     // local start time of the session
  int dayEndHour;      // day boundary (settings)
  bool dated;          // false while the clock was never set
  uint32_t foundMask;  // bit i = plant i found
  uint8_t last;        // plant of the previous session, or kNoSpecies
};

// Chances and guarantees for window plants (spec "Picking rules", step 2).
constexpr uint8_t kHoursChance = 3, kHoursGuarantee = 3;
constexpr uint8_t kSeasonChance = 8, kSeasonGuarantee = 5;
// Pool weights x10 (step 3): common 10, hours 3, seasons 2, milestones and feats 0.2.
constexpr uint16_t kWeightCommon = 100, kWeightHours = 30, kWeightSeasons = 20, kWeightRare = 2;

// Pick the plant for a session about to start. Updates the window counts.
// 1. A queued milestone or feat, oldest first (while undated: milestones only).
// 2. An unfound window plant whose window is open, narrowest first: chance
//    1 in 3 (hours) or 1 in 8 (seasons), sure on the 3rd or 5th session.
// 3. The weighted pool, never the same plant twice in a row.
// While undated, only common and milestone plants are picked.
uint8_t pickPlant(const PickInput& in, PickState& st, Rng& rng);

// Queue helpers (oldest first, no duplicates).
void queuePush(PickState& st, uint8_t species);
void queueRemove(PickState& st, uint8_t species);
bool queueHas(const PickState& st, uint8_t species);

// Marks rolled once per finished session (spec "Misprints and paw prints").
constexpr uint8_t kMisprintOdds = 25, kPawOdds = 40;
struct Marks {
  bool misprint;
  bool paw;
};
Marks rollMarks(Rng& rng);

// Ready's "3 sessions to something new.": sessions until the one that grows
// the nearest milestone plant not found yet, counting that session (number +
// 1 - total; 1 when the number is reached but the plant is not grown yet).
// 0 when none is left.
uint32_t sessionsToNextMilestone(uint32_t finishedTotal, uint32_t foundMask);

}  // namespace core
