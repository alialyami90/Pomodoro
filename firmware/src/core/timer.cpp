#include "timer.h"

namespace core {

static uint32_t minutesToMs(uint8_t m) { return static_cast<uint32_t>(m) * 60u * 1000u; }

uint32_t Timer::elapsedMs(uint32_t nowMs) const {
  switch (mode_) {
    case Mode::Focus:
    case Mode::ShortBreak:
    case Mode::LongBreak: {
      uint32_t e = (nowMs - startMs_) - pausedAccumMs_;
      return e > durationMs_ ? durationMs_ : e;
    }
    case Mode::Paused: {
      uint32_t e = (pausedAtMs_ - startMs_) - pausedAccumMs_;
      return e > durationMs_ ? durationMs_ : e;
    }
    case Mode::Pressed:
      return durationMs_;
    case Mode::Ready:
    default:
      return 0;
  }
}

uint32_t Timer::remainingMs(uint32_t nowMs) const {
  if (mode_ == Mode::Ready) return minutesToMs(settings_->focusMin);
  return durationMs_ - elapsedMs(nowMs);
}

uint16_t Timer::progressPermille(uint32_t nowMs) const {
  if (durationMs_ == 0 || mode_ == Mode::Ready) return 0;
  return static_cast<uint16_t>((static_cast<uint64_t>(elapsedMs(nowMs)) * 1000u) / durationMs_);
}

Event Timer::start(uint32_t nowMs) {
  if (mode_ != Mode::Ready) return Event::None;
  startSpan(nowMs, minutesToMs(settings_->focusMin));
  mode_ = Mode::Focus;
  return Event::FocusStarted;
}

Event Timer::pause(uint32_t nowMs) {
  if (mode_ != Mode::Focus) return Event::None;
  pausedAtMs_ = nowMs;
  mode_ = Mode::Paused;
  return Event::Paused;
}

Event Timer::resume(uint32_t nowMs) {
  if (mode_ != Mode::Paused) return Event::None;
  pausedAccumMs_ += nowMs - pausedAtMs_;
  mode_ = Mode::Focus;
  return Event::Resumed;
}

Event Timer::endEarly(uint32_t nowMs) {
  if (mode_ != Mode::Paused) return Event::None;
  (void)nowMs;
  lastFocusMinutes_ = static_cast<uint8_t>(elapsedMs(nowMs) / 60000u);
  mode_ = Mode::Ready;
  return Event::FocusAbandoned;
}

bool Timer::canPressEarly(uint32_t nowMs) const {
  return mode_ == Mode::Focus && remainingMs(nowMs) <= kPressEarlyWindowMs;
}

Event Timer::pressEarly(uint32_t nowMs) {
  if (!canPressEarly(nowMs)) return Event::None;
  return finishFocus(nowMs);
}

Event Timer::finishFocus(uint32_t nowMs) {
  uint32_t e = elapsedMs(nowMs);
  lastFocusMinutes_ = static_cast<uint8_t>((e + 30000u) / 60000u);
  mode_ = Mode::Pressed;
  return Event::FocusFinished;
}

Event Timer::beginBreak(uint32_t nowMs, uint16_t finishedToday) {
  if (mode_ != Mode::Pressed) return Event::None;
  uint8_t every = settings_->longEvery ? settings_->longEvery : 4;
  bool isLong = finishedToday > 0 && (finishedToday % every) == 0;
  mode_ = isLong ? Mode::LongBreak : Mode::ShortBreak;
  startSpan(nowMs, minutesToMs(isLong ? settings_->longMin : settings_->shortMin));
  return Event::BreakStarted;
}

Event Timer::skipBreak(uint32_t nowMs) {
  (void)nowMs;
  if (!isBreak()) return Event::None;
  mode_ = Mode::Ready;
  return Event::BreakSkipped;
}

Event Timer::tick(uint32_t nowMs) {
  switch (mode_) {
    case Mode::Focus:
      if (remainingMs(nowMs) == 0) return finishFocus(nowMs);
      return Event::None;
    case Mode::Paused:
      if (nowMs - pausedAtMs_ >= kMaxPauseMs) {
        lastFocusMinutes_ = static_cast<uint8_t>(elapsedMs(nowMs) / 60000u);
        mode_ = Mode::Ready;
        return Event::FocusAbandoned;
      }
      return Event::None;
    case Mode::ShortBreak:
    case Mode::LongBreak:
      if (remainingMs(nowMs) == 0) {
        mode_ = Mode::Ready;
        return Event::BreakEnded;
      }
      return Event::None;
    default:
      return Event::None;
  }
}

}  // namespace core
