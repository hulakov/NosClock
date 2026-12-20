#include "aw9523.h"
#include "esphome/core/log.h"
#include <driver/gpio.h>
#include <esp_rom_sys.h>

namespace nosclock {

static const char *const TAG = "nosclock.aw9523";

// Since board v3.0 the AW9523B RSTN pin is driven by GPIO3 and pulled to GND by R4,
// so the chip stays in reset until firmware releases it.
// On older boards GPIO3 is not connected and driving it is harmless.
static constexpr gpio_num_t RSTN_PIN = GPIO_NUM_3;

void Aw9523::setup(esphome::i2c::I2CBus *bus) {
  m_bus = bus;

  gpio_reset_pin(RSTN_PIN);
  gpio_set_direction(RSTN_PIN, GPIO_MODE_OUTPUT);
  gpio_set_level(RSTN_PIN, 1);

  // Out of reset the pins are in GPIO mode, high / Hi-Z (AD0 = AD1 = VCC), so the LEDs are off.
  // Switch to LED mode (dimming registers reset to 0 = off) as soon as the chip answers.
  bool ok = false;
  for (int attempt = 0; attempt < 100 && !ok; attempt++) {
    ok = write_reg(0x12, 0x00);  // REG_LED_P0
    if (!ok)
      esp_rom_delay_us(100);
  }
  if (!ok)
    ESP_LOGE(TAG, "AW9523B does not answer at 0x%02X", ADDR);
  write_reg(0x13, 0x00);  // REG_LED_P1
  write_reg(0x11, 0x03);  // REG_GCR

  // Initialize cache to a value that forces the first write
  for (int i = 0; i < 4; i++) {
    m_last_colors[i] = esphome::Color(99, 99, 99);
  }
}

bool Aw9523::write_reg(uint8_t reg, uint8_t value) {
  if (m_bus == nullptr)
    return false;
  uint8_t data[2] = {reg, value};
  return m_bus->write(ADDR, data, 2) == esphome::i2c::ERROR_OK;
}

void Aw9523::set_dot_color(int dot_index, esphome::Color color) {
  static const uint8_t REG_R[] = {0x26, 0x29, 0x2C, 0x2D};
  static const uint8_t REG_G[] = {0x27, 0x2A, 0x20, 0x2E};
  static const uint8_t REG_B[] = {0x28, 0x2B, 0x21, 0x2F};

  if (dot_index >= 0 && dot_index < 4) {
    if (color.r != m_last_colors[dot_index].r ||
        color.g != m_last_colors[dot_index].g ||
        color.b != m_last_colors[dot_index].b) {
      write_reg(REG_R[dot_index], color.r);
      write_reg(REG_G[dot_index], color.g);
      write_reg(REG_B[dot_index], color.b);
      m_last_colors[dot_index] = color;
    }
  }
}

} // namespace nosclock
