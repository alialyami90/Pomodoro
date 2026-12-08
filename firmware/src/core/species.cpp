#include "species.h"

namespace core {

// Mirrors the rule columns of the asset table (simulator check). Hours run
// from the 4 AM day boundary in the spec; the windows are clock hours.
static const PlantRule kRules[kSpeciesCount] = {
    {Tier::Common, Rule::Common, 0},             // focus flower
    {Tier::Common, Rule::Common, 0},             // patience fern
    {Tier::Common, Rule::Common, 0},             // study leaf
    {Tier::Common, Rule::Common, 0},             // break daisy
    {Tier::Hours, Rule::HourWindow, 411},        // morning tulip 4 to 11 AM
    {Tier::Hours, Rule::HourWindow, 1804},       // quiet lavender 6 PM to 4 AM
    {Tier::Milestones, Rule::TotalPlates, 30},   // memory ginkgo
    {Tier::Milestones, Rule::TotalPlates, 100},  // cat-tail
    {Tier::Feats, Rule::StreakDays, 7},          // catnip
    {Tier::Common, Rule::Common, 0},             // clover
    {Tier::Common, Rule::Common, 0},             // desk ivy
    {Tier::Hours, Rule::HourWindow, 408},        // morning glory 4 to 8 AM
    {Tier::Hours, Rule::HourWindow, 1114},       // noon sunflower 11 AM to 2 PM
    {Tier::Hours, Rule::HourWindow, 1517},       // chamomile 3 to 5 PM
    {Tier::Hours, Rule::Weekend, 0},             // weekend poppy
    {Tier::Seasons, Rule::Season, 3},            // cherry blossom
    {Tier::Seasons, Rule::Season, 3},            // crocus
    {Tier::Seasons, Rule::Season, 6},            // strawberry
    {Tier::Seasons, Rule::Season, 6},            // water lily
    {Tier::Seasons, Rule::Season, 9},            // toadstool
    {Tier::Seasons, Rule::Season, 9},            // maple
    {Tier::Seasons, Rule::Season, 12},           // snowdrop
    {Tier::Seasons, Rule::Season, 12},           // holly
    {Tier::Milestones, Rule::TotalPlates, 10},   // fiddlehead
    {Tier::Milestones, Rule::TotalPlates, 250},  // bamboo
    {Tier::Milestones, Rule::TotalPlates, 500},  // bonsai
    {Tier::Milestones, Rule::TotalPlates, 1000}, // yarrow
    {Tier::Feats, Rule::NoSkipRun, 4},           // sweet pea
    {Tier::Feats, Rule::ComebackDays, 7},        // revival fern
    {Tier::Feats, Rule::LongFocus, 45},          // bluebell
    {Tier::Feats, Rule::GoalDay, 1},             // edelweiss
    {Tier::Feats, Rule::DaysTotal, 30},          // forget-me-not
};

const PlantRule& plantRule(uint8_t species) { return kRules[species < kSpeciesCount ? species : 0]; }

bool windowOpen(uint8_t species, LocalTime t, int dayEndHour) {
  const PlantRule& r = plantRule(species);
  switch (r.rule) {
    case Rule::HourWindow: {
      const int from = r.value / 100, to = r.value % 100, h = hourOf(t);
      return from < to ? (h >= from && h < to) : (h >= from || h < to);
    }
    case Rule::Weekend: {
      const int wd = weekday(logicalDay(t, dayEndHour));  // 0 = Sunday
      return wd == 0 || wd == 6;
    }
    case Rule::Season: {
      const int m = civilFromDays(logicalDay(t, dayEndHour)).month;
      const int offset = (m - static_cast<int>(r.value) + 12) % 12;  // months since the season began
      return offset < 3;
    }
    default: return true;
  }
}

uint16_t windowHours(uint8_t species) {
  const PlantRule& r = plantRule(species);
  switch (r.rule) {
    case Rule::HourWindow: {
      const int from = r.value / 100, to = r.value % 100;
      return static_cast<uint16_t>(from < to ? to - from : 24 - from + to);
    }
    case Rule::Weekend: return 48;
    case Rule::Season: return 92 * 24;
    default: return 0xFFFF;
  }
}

void queuePush(PickState& st, uint8_t species) {
  if (queueHas(st, species) || st.queueLen >= kQueueCap) return;
  st.queue[st.queueLen++] = species;
}

void queueRemove(PickState& st, uint8_t species) {
  uint8_t keep = 0;
  for (uint8_t i = 0; i < st.queueLen; ++i)
    if (st.queue[i] != species) st.queue[keep++] = st.queue[i];
  st.queueLen = keep;
}

bool queueHas(const PickState& st, uint8_t species) {
  for (uint8_t i = 0; i < st.queueLen; ++i)
    if (st.queue[i] == species) return true;
  return false;
}

static bool isFound(uint32_t mask, uint8_t s) { return (mask >> s) & 1u; }

uint8_t pickPlant(const PickInput& in, PickState& st, Rng& rng) {
  // 1. Met and not found, oldest first. Undated: milestones only.
  for (uint8_t i = 0; i < st.queueLen; ++i) {
    const uint8_t s = st.queue[i];
    if (s >= kSpeciesCount || isFound(in.foundMask, s)) continue;
    if (!in.dated && plantRule(s).tier != Tier::Milestones) continue;
    return s;
  }

  // 2. Unfound window plants with an open window, narrowest first.
  if (in.dated) {
    uint8_t open[kSpeciesCount];
    uint8_t n = 0;
    for (uint8_t s = 0; s < kSpeciesCount; ++s) {
      const Tier t = plantRule(s).tier;
      if ((t != Tier::Hours && t != Tier::Seasons) || isFound(in.foundMask, s)) continue;
      if (!windowOpen(s, in.start, in.dayEndHour)) continue;
      if (st.windowCount[s] < 255) ++st.windowCount[s];  // this session is one in its window
      open[n++] = s;
    }
    // Insertion sort by window width (stable, so ties keep table order).
    for (uint8_t i = 1; i < n; ++i)
      for (uint8_t j = i; j > 0 && windowHours(open[j]) < windowHours(open[j - 1]); --j) {
        const uint8_t x = open[j];
        open[j] = open[j - 1];
        open[j - 1] = x;
      }
    for (uint8_t i = 0; i < n; ++i) {
      const uint8_t s = open[i];
      const bool hours = plantRule(s).tier == Tier::Hours;
      const uint8_t sure = hours ? kHoursGuarantee : kSeasonGuarantee;
      const uint8_t odds = hours ? kHoursChance : kSeasonChance;
      if (st.windowCount[s] >= sure || rng.below(odds) == 0) return s;
    }
  }

  // 3. Weighted pool: every common plant, plus found plants of the other
  //    tiers whose window is open. Never the same plant twice in a row.
  uint16_t weight[kSpeciesCount];
  uint32_t total = 0;
  for (uint8_t s = 0; s < kSpeciesCount; ++s) {
    const Tier t = plantRule(s).tier;
    uint16_t w = 0;
    if (t == Tier::Common) w = kWeightCommon;
    else if (!isFound(in.foundMask, s)) w = 0;
    else if (!in.dated && t != Tier::Milestones) w = 0;
    else if (t == Tier::Hours) w = windowOpen(s, in.start, in.dayEndHour) ? kWeightHours : 0;
    else if (t == Tier::Seasons) w = windowOpen(s, in.start, in.dayEndHour) ? kWeightSeasons : 0;
    else w = kWeightRare;
    if (s == in.last) w = 0;
    weight[s] = w;
    total += w;
  }
  if (total == 0) return in.last == 0 ? 1 : 0;
  uint32_t r = rng.below(total);
  for (uint8_t s = 0; s < kSpeciesCount; ++s) {
    if (r < weight[s]) return s;
    r -= weight[s];
  }
  return 0;
}

Marks rollMarks(Rng& rng) {
  Marks m;
  m.misprint = rng.below(kMisprintOdds) == 0;
  m.paw = rng.below(kPawOdds) == 0;
  return m;
}

uint32_t sessionsToNextMilestone(uint32_t finishedTotal, uint32_t foundMask) {
  uint32_t best = 0;
  for (uint8_t sp = 0; sp < kSpeciesCount; ++sp) {
    const PlantRule& r = plantRule(sp);
    if (r.rule != Rule::TotalPlates || (foundMask >> sp) & 1u) continue;
    // It grows in the session after the total reaches its number; once the
    // number is reached (queued, not grown yet) that is the next session.
    const uint32_t left = r.value >= finishedTotal ? r.value + 1 - finishedTotal : 1;
    if (best == 0 || left < best) best = left;
  }
  return best;
}

}  // namespace core
