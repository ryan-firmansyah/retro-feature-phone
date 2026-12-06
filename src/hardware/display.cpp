#include "display.h"
#include "config.h"

RetroLGFX::RetroLGFX() {
  {
    auto cfg = bus_.config();
    cfg.spi_host = SPI2_HOST;          // FSPI, pin IO_MUX native (12/11)
    cfg.spi_mode = TFT_SPI_MODE;
    cfg.freq_write = TFT_SPI_FREQ_HZ;
    cfg.freq_read = 16000000;
    cfg.spi_3wire = false;
    cfg.use_lock = true;
    cfg.dma_channel = SPI_DMA_CH_AUTO;
    cfg.pin_sclk = PIN_TFT_SCK;
    cfg.pin_mosi = PIN_TFT_MOSI;
    cfg.pin_miso = -1;                 // ST7789 tidak memakai MISO
    cfg.pin_dc = PIN_TFT_DC;
    bus_.config(cfg);
    panel_.setBus(&bus_);
  }
  {
    auto cfg = panel_.config();
    cfg.pin_cs = PIN_TFT_CS;
    cfg.pin_rst = PIN_TFT_RST;
    cfg.pin_busy = -1;
    cfg.memory_width = 240;            // GRAM ST7789 = 240x320
    cfg.memory_height = 320;
    cfg.panel_width = TFT_WIDTH;
    cfg.panel_height = TFT_HEIGHT;
    cfg.offset_x = 0;
    cfg.offset_y = 0;
    cfg.offset_rotation = 0;
    cfg.readable = false;
    cfg.invert = TFT_INVERT;
    cfg.rgb_order = false;
    cfg.dlen_16bit = false;
    cfg.bus_shared = (TFT_HAS_CS != 0);  // Bus dipakai bersama SD hanya bila ada CS
    panel_.config(cfg);
  }
  {
    auto cfg = light_.config();
    cfg.pin_bl = PIN_TFT_BL;
    cfg.invert = TFT_BL_INVERT;
    cfg.freq = 12000;
    cfg.pwm_channel = 7;
    light_.config(cfg);
    panel_.setLight(&light_);
  }
  setPanel(&panel_);
}

namespace display {

static RetroLGFX s_lcd;
static uint8_t s_brightness = 0;

bool begin() {
  if (!s_lcd.init()) return false;
  s_lcd.setRotation(TFT_ROTATION);
  s_lcd.fillScreen(TFT_BLACK);
  setBrightness(200);
  return true;
}

RetroLGFX& lcd() { return s_lcd; }

void setBrightness(uint8_t level) {
  s_brightness = level;
  s_lcd.setBrightness(level);
}

uint8_t brightness() { return s_brightness; }

}  // namespace display
