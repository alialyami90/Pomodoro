#include "lid.h"

#include <Arduino.h>

#include "board/board.h"

namespace services {
namespace {
bool stable = false;
bool last = false;
uint32_t changedAt = 0;
constexpr uint32_t kDebounceMs = 150;
}  // namespace

bool lidBegin() {
  pinMode(board::kLidHall, INPUT_PULLUP);
  stable = last = digitalRead(board::kLidHall) == (board::kLidClosedLevel ? HIGH : LOW);
  return stable;
}

bool lidPoll(bool& closed) {
  const bool now = digitalRead(board::kLidHall) == (board::kLidClosedLevel ? HIGH : LOW);
  if (now != last) {
    last = now;
    changedAt = millis();
  }
  if (now != stable && millis() - changedAt >= kDebounceMs) {
    stable = now;
    closed = stable;
    return true;
  }
  return false;
}

}  // namespace services
