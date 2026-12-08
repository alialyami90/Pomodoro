#include "power.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_sleep.h>

#include "board.h"

namespace board {

void powerBegin() {
  const gpio_num_t ctl = static_cast<gpio_num_t>(kBatControl);
  gpio_hold_dis(ctl);  // may still be held low from a power-off on USB
  pinMode(kBatControl, OUTPUT);
  digitalWrite(kBatControl, HIGH);
  gpio_hold_en(ctl);  // keep the latch through light and deep sleep
  pinMode(kBatKey, INPUT);
  analogSetPinAttenuation(kBatAdc, ADC_11db);
}

bool powerKeyDown() { return digitalRead(kBatKey) == (kBatKeyPressedLevel ? HIGH : LOW); }

int batteryMillivolts() {
  uint32_t sum = 0;
  constexpr int kReads = 8;
  for (int i = 0; i < kReads; ++i) sum += analogReadMilliVolts(kBatAdc);
  if (sum == 0) return -1;
  return static_cast<int>(sum / kReads) * kBatDividerNum;
}

void powerOff() {
  const gpio_num_t ctl = static_cast<gpio_num_t>(kBatControl);
  gpio_hold_dis(ctl);
  digitalWrite(kBatControl, LOW);
  gpio_hold_en(ctl);
  // On battery the power stays on only while the key is still held, so the
  // board switches off when it is released. On USB we are still running after
  // that: wait for the release (or the wake below fires at once), then sleep
  // until the next press.
  const uint32_t t0 = millis();
  while (powerKeyDown() && millis() - t0 < 10000u) delay(10);
  delay(200);
  esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(kBatKey), kBatKeyPressedLevel ? 1 : 0);
  esp_deep_sleep_start();
}

}  // namespace board
