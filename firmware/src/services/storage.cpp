#include "storage.h"

#include <Arduino.h>
#include <Preferences.h>

#include <limits.h>
#include <stdio.h>

namespace services {

using core::History;
using core::LoadStatus;
using core::Section;

static Preferences prefs;
static const char* kNs = "flora";
static constexpr uint32_t kSettingsVersion = 1;
// Settings and marks are stored as raw structs. A size change must bump
// kSettingsVersion (or add a marks version) so old blobs are kept, not misread.
static_assert(sizeof(core::Settings) == 12, "Settings changed: bump kSettingsVersion and update this size");
static_assert(sizeof(core::WrapupMarks) == 16, "WrapupMarks changed: version the 'mk' blob and update this size");

static void monthKeyName(int32_t month, char out[12]) {
  const int y = static_cast<int>(month / 12);
  const int m = static_cast<int>(month % 12) + 1;
  snprintf(out, 12, "p%04d%02d", y, m);
}

bool Storage::begin() {
  bufCap_ = History::maxBlobSize(Section::Days);
  if (History::maxBlobSize(Section::Plates) > bufCap_) bufCap_ = History::maxBlobSize(Section::Plates);
  buf_ = static_cast<uint8_t*>(malloc(bufCap_));
  return buf_ != nullptr && prefs.begin(kNs, false);
}

// Copy an unreadable blob to "b_<key>" once, so a later save never loses it.
static void backup(const char* key, const uint8_t* data, size_t len) {
  char bk[16];
  snprintf(bk, sizeof(bk), "b_%s", key);
  if (prefs.isKey(bk)) return;  // keep the first (oldest) backup
  prefs.putBytes(bk, data, len);
  Serial.printf("storage: kept unreadable '%s' as '%s'\n", key, bk);
}

static LoadStatus loadKey(const char* key, Section sec, History& h, uint8_t* buf, size_t cap, LoadReport& r,
                          bool& writable) {
  const size_t len = prefs.getBytesLength(key);
  if (len == 0) return LoadStatus::Ok;  // nothing saved yet
  // A blob bigger than this build's buffer most likely comes from a newer firmware.
  // Read it whole anyway so the version check runs, and never write over it.
  uint8_t* big = nullptr;
  if (len > cap) {
    big = static_cast<uint8_t*>(malloc(len));
    writable = false;
    if (!big) {
      r.anyTooNew = true;
      return LoadStatus::TooNew;
    }
    buf = big;
  }
  if (prefs.getBytes(key, buf, len) != len) {
    r.anyCorrupt = true;
    free(big);
    return LoadStatus::Corrupt;
  }
  const LoadStatus st = h.load(sec, buf, len);
  if (st == LoadStatus::Corrupt) {
    r.anyCorrupt = true;
    backup(key, buf, len);
  } else if (st == LoadStatus::TooNew) {
    r.anyTooNew = true;
    backup(key, buf, len);
    writable = false;
  } else if (big) {
    // Read fine but oversized: keep it safe all the same.
    r.anyTooNew = true;
    backup(key, buf, len);
  }
  free(big);
  return st;
}

// Back up a blob whose length is not what this build expects.
static void backupKey(const char* key, size_t len) {
  uint8_t* tmp = static_cast<uint8_t*>(malloc(len));
  if (!tmp) return;
  if (prefs.getBytes(key, tmp, len) == len) backup(key, tmp, len);
  free(tmp);
}

LoadReport Storage::load(core::Settings& s, core::WrapupMarks& m, History& h, int32_t nowMonthKey) {
  LoadReport r;
  // Settings: version word + struct. Unknown version or size -> defaults, old blob kept.
  const size_t slen = prefs.getBytesLength("set");
  if (slen == sizeof(uint32_t) + sizeof(core::Settings)) {
    uint8_t tmp[sizeof(uint32_t) + sizeof(core::Settings)];
    prefs.getBytes("set", tmp, sizeof(tmp));
    uint32_t v;
    memcpy(&v, tmp, 4);
    if (v == kSettingsVersion) memcpy(&s, tmp + 4, sizeof(s));
    else backup("set", tmp, sizeof(tmp));
  } else if (slen > 0) {
    backupKey("set", slen);
  }
  s.sanitize();
  const size_t mlen = prefs.getBytesLength("mk");
  if (mlen == sizeof(m)) prefs.getBytes("mk", &m, sizeof(m));
  else if (mlen > 0) backupKey("mk", mlen);

  h.clear();
  loadKey("meta", Section::Meta, h, buf_, bufCap_, r, historyWritable_);
  loadKey("days", Section::Days, h, buf_, bufCap_, r, historyWritable_);
  loadKey("yrs", Section::Years, h, buf_, bufCap_, r, historyWritable_);
  // Plates: by date, the current and previous month (sketch-only months too).
  // Without a valid clock, every month of the years in the totals plus the
  // last two years is tried. NVS lookups are cheap.
  auto tryMonth = [&](int32_t mk) {
    char key[12];
    monthKeyName(mk, key);
    if (prefs.isKey(key)) loadKey(key, Section::Plates, h, buf_, bufCap_, r, historyWritable_);
  };
  if (nowMonthKey != INT32_MIN) {
    tryMonth(nowMonthKey - 1);
    tryMonth(nowMonthKey);
  } else {
    int newest = 0;
    for (size_t i = 0; i < h.yearCount(); ++i)
      if (h.yearAt(i).year > newest) newest = h.yearAt(i).year;
    if (newest > 0)
      for (int32_t mk = (newest - 1) * 12; mk < (newest + 2) * 12; ++mk) tryMonth(mk);
  }

  const size_t plen = prefs.getBytesLength("pend");
  if (plen > 0 && plen <= bufCap_ && prefs.getBytes("pend", buf_, plen) == plen) {
    r.hadPending = core::loadPending(buf_, plen, r.pending);
  }
  return r;
}

void Storage::saveSettings(const core::Settings& s) {
  uint8_t tmp[sizeof(uint32_t) + sizeof(core::Settings)];
  memcpy(tmp, &kSettingsVersion, 4);
  memcpy(tmp + 4, &s, sizeof(s));
  prefs.putBytes("set", tmp, sizeof(tmp));
}

void Storage::saveMarks(const core::WrapupMarks& m) { prefs.putBytes("mk", &m, sizeof(m)); }

void Storage::savePlate(const History& h, const core::Plate& p, int dayEndHour) {
  if (!historyWritable_) return;
  size_t n;
  if ((n = h.save(Section::Meta, buf_, bufCap_))) prefs.putBytes("meta", buf_, n);
  if ((n = h.save(Section::Days, buf_, bufCap_))) prefs.putBytes("days", buf_, n);
  if ((n = h.save(Section::Years, buf_, bufCap_))) prefs.putBytes("yrs", buf_, n);
  const int32_t month = History::plateMonth(p, dayEndHour);
  char key[12];
  monthKeyName(month, key);
  if ((n = h.save(Section::Plates, buf_, bufCap_, month, dayEndHour))) prefs.putBytes(key, buf_, n);
}

void Storage::savePending(const core::PendingPlate& p) {
  const size_t n = core::savePending(p, buf_, bufCap_);
  if (n) prefs.putBytes("pend", buf_, n);
}

void Storage::clearPending() {
  if (prefs.isKey("pend")) prefs.remove("pend");
}

void Storage::pruneMonths(int32_t currentMonthKey) {
  // Plates older than the previous month are not needed (day summaries keep the totals).
  for (int32_t mk = currentMonthKey - 2; mk >= currentMonthKey - 26; --mk) {
    char key[12];
    monthKeyName(mk, key);
    if (prefs.isKey(key)) prefs.remove(key);
  }
}

void Storage::eraseHistory() {
  const char* keys[] = {"meta", "days", "yrs", "pend", "mk"};
  for (const char* k : keys)
    if (prefs.isKey(k)) prefs.remove(k);
  // Month keys: remove anything that looks like pYYYYMM for the last 30 years.
  // NVS has no key iteration in Preferences, so walk a bounded range.
  for (int y = 2024; y <= 2056; ++y)
    for (int mo = 0; mo < 12; ++mo) {
      char key[12];
      monthKeyName(static_cast<int32_t>(y) * 12 + mo, key);
      if (prefs.isKey(key)) prefs.remove(key);
    }
  historyWritable_ = true;
}

}  // namespace services
