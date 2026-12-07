#include "species.h"

namespace core {

static const SpeciesInfo kInfo[kSpeciesCount] = {
    {"Pomodorus focalis", "focus flower", "Common", false},
    {"Filix patientia", "patience fern", "Common", false},
    {"Monstera studiosa", "study leaf", "Common", false},
    {"Bellis brevis", "short-break daisy", "Common", false},
    {"Tulipa matutina", "morning tulip", "Plates started before 11 AM", false},
    {"Lavandula quieta", "quiet lavender", "Plates started after 6 PM", false},
    {"Ginkgo memoria", "memory ginkgo", "30 plates in total", true},
    {"Typha felina", "cat-tail", "100 plates in total", true},
    {"Nepeta cataria", "catnip", "A 7-day streak", true},
};

const SpeciesInfo& speciesInfo(Species s) {
  uint8_t i = static_cast<uint8_t>(s);
  return kInfo[i < kSpeciesCount ? i : 0];
}

bool isMorning(int hour, int dayEndHour) { return hour >= dayEndHour && hour < kTulipBeforeHour; }
bool isEvening(int hour, int dayEndHour) { return hour >= kLavenderFromHour || hour < dayEndHour; }

static bool found(const PickContext& c, Species s) {
  return (c.foundMask >> static_cast<uint8_t>(s)) & 1u;
}

bool rareRuleMet(Species s, const PickContext& c) {
  switch (s) {
    case Species::MemoryGinkgo: return c.finishedTotal >= kGinkgoPlates;
    case Species::CatTail: return c.finishedTotal >= kCatTailPlates;
    case Species::Catnip: return c.streak >= kCatnipStreak;
    default: return false;
  }
}

Species pickSpecies(const PickContext& c, Rng& rng) {
  // Newly unlocked rare species, rarest first.
  static const Species kRares[] = {Species::Catnip, Species::CatTail, Species::MemoryGinkgo};
  for (Species s : kRares) {
    if (!found(c, s) && rareRuleMet(s, c)) return s;
  }

  Species pool[kSpeciesCount];
  uint8_t n = 0;
  for (uint8_t i = 0; i < kSpeciesCount; ++i) {
    Species s = static_cast<Species>(i);
    bool ok;
    switch (s) {
      case Species::MorningTulip: ok = isMorning(c.hour, c.dayEndHour); break;
      case Species::QuietLavender: ok = isEvening(c.hour, c.dayEndHour); break;
      case Species::MemoryGinkgo:
      case Species::CatTail:
      case Species::Catnip: ok = found(c, s); break;
      default: ok = true; break;
    }
    if (ok && i != c.last) pool[n++] = s;
  }
  if (n == 0) return Species::FocusFlower;
  return pool[rng.below(n)];
}

}  // namespace core
