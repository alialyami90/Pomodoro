// Pomodoro timer firmware entry point.
// Milestone 1 skeleton: boots and logs over USB serial. The timer core,
// services and LVGL screens are added in later milestones (see docs/plan.md).
#include <Arduino.h>

#include "board/board.h"

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("Flora of Focus booting on %s\n", board::kName);
}

void loop() {
  delay(1000);
}
