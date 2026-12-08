#include "sound.h"

#include <Arduino.h>
#include <ESP_I2S.h>

#include <atomic>

#include "board/board.h"
#include "ui/assets/herb_sounds.h"

namespace services {
namespace {

I2SClass i2s;
QueueHandle_t queue = nullptr;

struct Request {
  const herb_sound_t* snd;
  const herb_sound_t* over;  // mixed in from sample overAt (bell + thunk), or null
  uint32_t overAt;
  uint8_t gainPct;
};

// Focus end: the press thunk lands with the stamp, 0.4 s into the bell (build-notes "Sound").
constexpr uint32_t kThunkAt = HERB_SOUND_RATE * 4 / 10;

// Starting gains; tune on the real speaker (build-notes.md "Sound").
constexpr uint8_t kSoftGain = 35;
constexpr uint8_t kFullGain = 70;
constexpr uint8_t kLidClosedBoost = 20;

// The I2S clocks run only around a sound (review F2): the DAC goes to standby
// when they stop. Started on demand, stopped kIdleStopMs after the last sound.
constexpr uint32_t kIdleStopMs = 1000;
volatile bool running = false;
// Sounds asked for and not yet played: counted up in soundPlay() before the
// request is queued, down only after it has been written (while `running` is
// still true). So soundBusy() has no gap between dequeue and playback, and
// light sleep cannot start in it.
std::atomic<int> outstanding{0};

// Mono samples go to both slots (F18): which PCM5101 output feeds the amp is
// not clear from the schematic. UNVERIFIED until bring-up.
bool start() {
  i2s.setPins(board::kI2sBclk, board::kI2sLrck, board::kI2sDout);
  if (!i2s.begin(I2S_MODE_STD, HERB_SOUND_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_BOTH)) {
    Serial.println("sound: I2S init failed");
    return false;
  }
  running = true;
  return true;
}

void task(void*) {
  static int16_t chunk[256];
  Request r;
  for (;;) {
    if (xQueueReceive(queue, &r, running ? pdMS_TO_TICKS(kIdleStopMs) : portMAX_DELAY) != pdTRUE) {
      i2s.end();  // idle: stop the clocks
      running = false;
      continue;
    }
    if (!running) {
      if (!start()) {
        --outstanding;
        continue;
      }
      // Lead with ~30 ms of silence so the DAC unmutes before the sound.
      memset(chunk, 0, sizeof(chunk));
      for (int k = 0; k < 3; ++k) i2s.write(reinterpret_cast<uint8_t*>(chunk), sizeof(chunk));
    }
    uint32_t total = r.snd->n;
    if (r.over && r.overAt + r.over->n > total) total = r.overAt + r.over->n;
    for (uint32_t i = 0; i < total; i += 256) {
      const uint32_t n = (total - i) < 256 ? (total - i) : 256;
      for (uint32_t k = 0; k < n; ++k) {
        const uint32_t at = i + k;
        int32_t v = at < r.snd->n ? r.snd->pcm[at] : 0;
        if (r.over && at >= r.overAt && at - r.overAt < r.over->n) v += r.over->pcm[at - r.overAt];
        v = v * r.gainPct / 100;
        chunk[k] = static_cast<int16_t>(v > 32767 ? 32767 : (v < -32768 ? -32768 : v));
      }
      i2s.write(reinterpret_cast<uint8_t*>(chunk), n * sizeof(int16_t));
    }
    // A little silence so the DAC does not click at the end.
    memset(chunk, 0, sizeof(chunk));
    i2s.write(reinterpret_cast<uint8_t*>(chunk), sizeof(chunk));
    --outstanding;  // played; `running` stays true until the idle stop
  }
}

}  // namespace

bool soundBegin() {
  // I2S starts with the first sound (see task()).
  queue = xQueueCreate(4, sizeof(Request));
  xTaskCreatePinnedToCore(task, "sound", 3072, nullptr, 2, nullptr, 0);
  return true;
}

void soundPlay(app::Sound s, core::Chime chime, bool lidClosed) {
  if (!queue || chime == core::Chime::Off) return;
  Request r{};
  switch (s) {
    case app::Sound::Press: r.snd = &herb_snd_press; break;
    case app::Sound::BellAndPress:
      r.snd = &herb_snd_bell;
      r.over = &herb_snd_press;
      r.overAt = kThunkAt;
      break;
    case app::Sound::NewSpecies: r.snd = &herb_snd_chime_new; break;
    case app::Sound::Bell: r.snd = &herb_snd_bell; break;
    case app::Sound::Page:
      if (chime != core::Chime::Full) return;  // page sound only on "full"
      r.snd = &herb_snd_page;
      break;
    default: return;
  }
  uint8_t g = chime == core::Chime::Full ? kFullGain : kSoftGain;
  if (lidClosed) g = static_cast<uint8_t>(g + kLidClosedBoost > 100 ? 100 : g + kLidClosedBoost);
  r.gainPct = g;
  ++outstanding;
  if (xQueueSend(queue, &r, 0) != pdTRUE) --outstanding;
}

bool soundBusy() { return outstanding.load() > 0 || running; }

}  // namespace services
