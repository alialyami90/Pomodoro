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

// Every write is checked (review F16): a failed save is logged and remembered,
// so it is never silent. Each save (one call below) that writes every key
// clears it again: the "not saved" sign goes on the next good save (UI PR 21).
static bool gFailed = false;
static bool gSaveOk = true;  // all writes of the save in progress succeeded
static void beginSave() { gSaveOk = true; }
static void endSave() { gFailed = !gSaveOk; }
static bool put(const char* key, const void* data, size_t n) {
  if (prefs.putBytes(key, data, n) == n) return true;
  gSaveOk = false;
  gFailed = true;
  Serial.printf("storage: could not save '%s' (%u bytes)\n", key, static_cast<unsigned>(n));
  return false;
}

static void monthKeyName(int32_t month, char out[12]) {
  const int y = static_cast<int>(month / 12);
  const int m = static_cast<int>(month % 12) + 1;
  snprintf(out, 12, "p%04d%02d", y, m);
}

bool Storage::begin() {
  bufCap_ = History::maxBlobSize(Section::Days);
  if (History::maxBlobSize(Section::Plates) > bufCap_) bufCap_ = History::maxBlobSize(Section::Plates);
  buf_ = static_cast<uint8_t*>(malloc(bufCap_));
  if (!buf_ || !prefs.begin(kNs, false)) {
    gFailed = true;
    historyWritable_ = false;
    Serial.println("storage: NVS could not be opened; nothing will be saved this boot");
    return false;
  }
  return true;
}

// Copy an unreadable blob to "b_<key>" once, so a later save never loses it.
static void backup(const char* key, const uint8_t* data, size_t len) {
  char bk[16];
  snprintf(bk, sizeof(bk), "b_%s", key);
  if (prefs.isKey(bk)) return;  // keep the first (oldest) backup
  put(bk, data, len);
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

LoadReport Storage::load(core::Settings& s, core::WrapupMarks& m, History& h) {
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
  // Plates: the two months meta names (version 2). Version-1 meta names none:
  // then every month of the years in the totals is tried, once, and the next
  // plate removes what is not kept. NVS lookups are cheap.
  knownCount_ = 0;
  auto tryMonth = [&](int32_t mk) {
    char key[12];
    monthKeyName(mk, key);
    if (!prefs.isKey(key)) return;
    const LoadStatus st = loadKey(key, Section::Plates, h, buf_, bufCap_, r, historyWritable_);
    // Only a month that loaded, or whose bytes are safe in a backup, may be
    // removed later; a failed read with no backup stays in flash untouched.
    char bk[16];
    snprintf(bk, sizeof(bk), "b_%s", key);
    if ((st == LoadStatus::Ok || prefs.isKey(bk)) && knownCount_ < kMaxKnownMonths) knownMonths_[knownCount_++] = mk;
  };
  if (h.keptMonth(0) != History::kNoMonth) {
    tryMonth(h.keptMonth(0));
    if (h.keptMonth(1) != History::kNoMonth) tryMonth(h.keptMonth(1));
  } else {
    int newest = 0;
    for (size_t i = 0; i < h.yearCount(); ++i)
      if (h.yearAt(i).year > newest) newest = h.yearAt(i).year;
    if (newest > 0)
      for (int32_t mk = (newest - 1) * 12; mk < (newest + 2) * 12; ++mk) tryMonth(mk);
  }
  // Plants (per-plant counts, picker state) and Undated (sessions saved on the
  // unset clock): new with the critique. Without "plants" the counts are
  // rebuilt from the year totals (History::finishLoad).
  const bool hadPlants = prefs.isKey("plants") &&
                         loadKey("plants", Section::Plants, h, buf_, bufCap_, r, historyWritable_) == LoadStatus::Ok;
  loadKey("undat", Section::Undated, h, buf_, bufCap_, r, historyWritable_);
  h.finishLoad(hadPlants, s.dayEndHour);

  const size_t plen = prefs.getBytesLength("pend");
  if (plen > 0 && plen <= bufCap_ && prefs.getBytes("pend", buf_, plen) == plen) {
    r.hadPending = core::loadPending(buf_, plen, r.pending);
  }
  return r;
}

void Storage::saveSettings(const core::Settings& s) {
  beginSave();
  uint8_t tmp[sizeof(uint32_t) + sizeof(core::Settings)];
  memcpy(tmp, &kSettingsVersion, 4);
  memcpy(tmp + 4, &s, sizeof(s));
  put("set", tmp, sizeof(tmp));
  endSave();
}

void Storage::saveMarks(const core::WrapupMarks& m) {
  beginSave();
  put("mk", &m, sizeof(m));
  endSave();
}

// Meta, days, years, plants and the undated sessions: everything but months.
bool Storage::saveTotals(const History& h) {
  size_t n;
  bool ok = true;
  if ((n = h.save(Section::Meta, buf_, bufCap_))) ok &= put("meta", buf_, n);
  if ((n = h.save(Section::Days, buf_, bufCap_))) ok &= put("days", buf_, n);
  if ((n = h.save(Section::Years, buf_, bufCap_))) ok &= put("yrs", buf_, n);
  if ((n = h.save(Section::Plants, buf_, bufCap_))) ok &= put("plants", buf_, n);
  if (h.undatedCount() > 0) {
    if ((n = h.save(Section::Undated, buf_, bufCap_))) ok &= put("undat", buf_, n);
  } else if (prefs.isKey("undat")) {
    prefs.remove("undat");
  }
  return ok;
}

bool Storage::saveMonth(const History& h, int32_t month, int dayEndHour) {
  if (!h.keepsMonth(month)) return true;
  char key[12];
  monthKeyName(month, key);
  size_t n;
  // If the new month could not be written, the caller keeps every old month key too.
  if ((n = h.save(Section::Plates, buf_, bufCap_, month, dayEndHour)) && !put(key, buf_, n)) return false;
  bool known = false;
  for (int i = 0; i < knownCount_; ++i) known |= knownMonths_[i] == month;
  if (!known && knownCount_ < kMaxKnownMonths) knownMonths_[knownCount_++] = month;
  return true;
}

void Storage::savePlate(const History& h, const core::Plate& p, int dayEndHour) {
  if (!historyWritable_) return;
  beginSave();
  saveTotals(h);
  // An undated session lives in "undat" (saved above), not in a month.
  if (p.undated() || saveMonth(h, History::plateMonth(p, dayEndHour), dayEndHour)) forgetMonths(h);
  endSave();
}

void Storage::saveHistory(const History& h, int dayEndHour) {
  if (!historyWritable_) return;
  beginSave();
  saveTotals(h);
  bool ok = true;
  for (int i = 0; i < 2; ++i)
    if (h.keptMonth(i) != History::kNoMonth) ok &= saveMonth(h, h.keptMonth(i), dayEndHour);
  if (ok) forgetMonths(h);
  endSave();
}

void Storage::savePending(const core::PendingPlate& p) {
  if (!buf_) return;  // begin() failed: there is nowhere to build the record
  beginSave();
  const size_t n = core::savePending(p, buf_, bufCap_);
  if (n) put("pend", buf_, n);
  endSave();
}

void Storage::clearPending() {
  if (prefs.isKey("pend")) prefs.remove("pend");
}

// Remove month keys the history no longer keeps. Runs only after a plate is
// saved, so it moves with the data, not with the clock (review F3).
// If power is lost between the new month's write and this, the old month key
// stays in flash as an orphan until Settings > reset. It is small (one month
// of plates at most) and is never loaded, because meta names the kept months.
void Storage::forgetMonths(const History& h) {
  int keep = 0;
  for (int i = 0; i < knownCount_; ++i) {
    const int32_t mk = knownMonths_[i];
    if (h.keepsMonth(mk)) {
      knownMonths_[keep++] = mk;
      continue;
    }
    char key[12];
    monthKeyName(mk, key);
    if (prefs.isKey(key)) prefs.remove(key);
  }
  knownCount_ = keep;
}

void Storage::eraseHistory() {
  const char* keys[] = {"meta", "days", "yrs", "pend", "mk", "plants", "undat"};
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
  knownCount_ = 0;
}

bool Storage::failed() const { return gFailed; }

}  // namespace services
