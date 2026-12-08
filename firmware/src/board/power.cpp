#include "power.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/usb_serial_jtag.h>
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

bool powerUsbConnected() { return usb_serial_jtag_is_connected(); }

bool powerLightSleep(uint32_t ms, bool lidClosedNow, bool touchWakes) {
  const gpio_num_t lid = static_cast<gpio_num_t>(kLidHall);
  const gpio_num_t tp = static_cast<gpio_num_t>(kTouchInt);
  // Wake when the lid pin leaves its current level.
  const bool closedLevelHigh = kLidClosedLevel;
  const bool lidLevelNowHigh = lidClosedNow ? closedLevelHigh : !closedLevelHigh;
  gpio_wakeup_enable(lid, lidLevelNowHigh ? GPIO_INTR_LOW_LEVEL : GPIO_INTR_HIGH_LEVEL);
  if (touchWakes) {
    // The touch ISR must not run on the low level, or it re-enters until the
    // task starves; it is only a wake source during sleep.
    gpio_intr_disable(tp);
    gpio_wakeup_enable(tp, GPIO_INTR_LOW_LEVEL);
  }
  // The PWR key wakes too, so a long press to switch off is seen at once.
  const gpio_num_t key = static_cast<gpio_num_t>(kBatKey);
  gpio_wakeup_enable(key, kBatKeyPressedLevel ? GPIO_INTR_HIGH_LEVEL : GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(ms) * 1000u);
  esp_light_sleep_start();
  const bool byPin = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO;
  gpio_wakeup_disable(lid);
  gpio_wakeup_disable(key);
  if (touchWakes) gpio_wakeup_disable(tp);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
  // gpio_wakeup_enable() switches the pin interrupt to level mode; put the
  // touch edge interrupt back (attachInterrupt in board/touch).
  if (touchWakes) {
    gpio_set_intr_type(tp, GPIO_INTR_NEGEDGE);
    gpio_intr_enable(tp);
  }
  return byPin;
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
