#include "plant_text.h"

#include <stdio.h>

#include "assets/herb_species.h"

namespace ui {

static const herb_species_t& sp(uint8_t s) { return herb_species[s < HERB_SPECIES_COUNT ? s : 0]; }

void plantName(char* out, size_t cap, uint8_t species) {
  snprintf(out, cap, "%s", sp(species).common);
  if (cap && out[0] >= 'a' && out[0] <= 'z') out[0] = static_cast<char>(out[0] - 32);
}

void plantNameCaps(char* out, size_t cap, uint8_t species) {
  snprintf(out, cap, "%s", sp(species).common);
  for (char* p = out; *p; ++p)
    if (*p >= 'a' && *p <= 'z') *p = static_cast<char>(*p - 32);
}

void plantHow(char* out, size_t cap, uint8_t species) {
  static const char* kTier[] = {"COMMON", "HOURS AND DAYS", "SEASON", "MILESTONE", "FEAT"};
  const herb_species_t& s = sp(species);
  const unsigned t = s.tier < 5 ? static_cast<unsigned>(s.tier) : 0u;
  snprintf(out, cap, "%s \xC2\xB7 %s", kTier[t], s.rule_text);
}

const char* plantNote(uint8_t species) {
  // In herb_species_id_t order. Two lines at most in the 160 px column (the sim checks).
  static const char* kNote[HERB_SPECIES_COUNT] = {
      "The house flower. Any session will do.",  // focus flower
      "Unrolls one leaflet at a time.",  // patience fern
      "Split leaves let the light through.",  // study leaf
      "It opens again after every break.",  // break daisy
      "Opens with the first coffee.",  // morning tulip
      "Found when the light goes soft.",  // quiet lavender
      "Thirty sessions. It remembers each.",  // memory ginkgo
      "A hundred sessions. Soft as a tail.",  // cat-tail
      "Every cat you know will approve.",  // catnip
      "Luck is mostly showing up.",  // clover
      "It climbs the desk lamp a little.",  // desk ivy
      "Up early, and so were you.",  // morning glory
      "Turns to face the midday sun.",  // noon sunflower
      "Grown while the kettle boils.",  // chamomile
      "Only opens on slow days off.",  // weekend poppy
      "Here for a few weeks of spring.",  // cherry blossom
      "First colour through the snow.",  // crocus
      "Sweet, small, and only in summer.",  // strawberry
      "Floats through a long afternoon.",  // water lily
      "Comes up after the autumn rain.",  // toadstool
      "Turns amber one leaf at a time.",  // maple
      "Rings in the cold without a sound.",  // snowdrop
      "Keeps its green all winter.",  // holly
      "Ten sessions. The first curl.",  // fiddlehead
      "Two hundred and fifty, node by node.",  // bamboo
      "Five hundred small, patient cuts.",  // bonsai
      "A thousand sessions, a thousand buds.",  // yarrow
      "Four sessions, every break taken.",  // sweet pea
      "Dry for days, green again today.",  // revival fern
      "One long, unbroken focus.",  // bluebell
      "Grows where the day's goal is reached.",  // edelweiss
      "Thirty days. It won't forget them.",  // forget-me-not
  };
  return kNote[species < HERB_SPECIES_COUNT ? species : 0];
}

void plantHint(char* out, size_t cap, uint8_t species) {
  snprintf(out, cap, "%s", herb_species[species < HERB_SPECIES_COUNT ? species : 0].rule_text);
}

}  // namespace ui
