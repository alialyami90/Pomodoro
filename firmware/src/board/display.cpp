#include "display.h"

#define LGFX_USE_V1
#include <Arduino.h>
#include <LovyanGFX.hpp>

#include "board.h"

namespace board {
namespace {

class Lgfx : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 panel_;
  lgfx::Bus_SPI bus_;
  lgfx::Light_PWM light_;

 public:
  Lgfx() {
    {
      auto c = bus_.config();
      c.spi_host = SPI2_HOST;
      c.spi_mode = 0;
      c.freq_write = kLcdSpiHz;
      c.freq_read = 16000000;
      c.spi_3wire = true;
      c.use_lock = true;
      c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = kLcdSclk;
      c.pin_mosi = kLcdMosi;
      c.pin_miso = kLcdMiso;
      c.pin_dc = kLcdDc;
      bus_.config(c);
      panel_.setBus(&bus_);
    }
    {
      auto c = panel_.config();
      c.pin_cs = kLcdCs;
      c.pin_rst = kLcdRst;
      c.pin_busy = -1;
      c.panel_width = kPanelWidth;
      c.panel_height = kPanelHeight;
      c.offset_x = 0;
      c.offset_y = 0;
      c.offset_rotation = 0;
      c.readable = false;
      c.invert = true;  // UNVERIFIED: most ST7789 IPS panels need inversion
      c.rgb_order = false;
      c.dlen_16bit = false;
      c.bus_shared = false;
      panel_.config(c);
    }
    {
      auto c = light_.config();
      c.pin_bl = kLcdBacklight;
      c.invert = false;
      c.freq = 20000;
      c.pwm_channel = 7;
      light_.config(c);
      panel_.setLight(&light_);
    }
    setPanel(&panel_);
  }
};

Lgfx lcd;

}  // namespace

bool displayBegin() {
  if (!lcd.init()) return false;
  lcd.setRotation(kRotation);
  lcd.setColorDepth(16);
  lcd.fillScreen(0xF79C);  // paper, so power-on is calm
  return true;
}

void displayPush(int x, int y, int w, int h, const uint16_t* px) {
  lcd.startWrite();
  lcd.setAddrWindow(x, y, w, h);
  // LVGL renders RGB565 in native (little-endian) order; the panel wants
  // big-endian, so let LovyanGFX swap while it streams.
  lcd.writePixels(reinterpret_cast<const lgfx::rgb565_t*>(px), w * h);
  lcd.endWrite();
}

void displaySleep(bool sleep) {
  if (sleep) {
    lcd.sleep();
  } else {
    lcd.wakeup();
    delay(5);  // ST7789: 5 ms after sleep-out before the next command
  }
}

void displaySetBacklight(uint8_t percent) {
  lcd.setBrightness(static_cast<uint8_t>((static_cast<uint32_t>(percent) * 255u) / 100u));
}

}  // namespace board
