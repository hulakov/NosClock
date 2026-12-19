#include "nos_tubes.h"
#include "esphome/core/helpers.h"
#include <driver/gpio.h>
#include <esp_rom_sys.h>
#include <cmath>

namespace nosclock {

// HV5222 control lines, level-shifted to 12 V by U401 (CD4504).
// LAMPS_EN (GPIO6) is the PWM brightness output, configured in YAML (ledc).
static constexpr gpio_num_t PIN_CLK = GPIO_NUM_5;
static constexpr gpio_num_t PIN_DATA = GPIO_NUM_7;
static constexpr gpio_num_t PIN_STR = GPIO_NUM_10;

void NosTubes::setup() {
  gpio_reset_pin(PIN_CLK);
  gpio_reset_pin(PIN_DATA);
  gpio_set_direction(PIN_CLK, GPIO_MODE_OUTPUT);
  gpio_set_direction(PIN_DATA, GPIO_MODE_OUTPUT);

  // Keep the strobe low so the latches hold their contents while data is shifted.
  gpio_reset_pin(PIN_STR);
  gpio_set_direction(PIN_STR, GPIO_MODE_OUTPUT);
  gpio_set_level(PIN_STR, 0);
}

void NosTubes::strobe() {
  // STR high makes the latches transparent; the falling edge keeps the new data.
  gpio_set_level(PIN_STR, 1);
  esp_rom_delay_us(1);
  gpio_set_level(PIN_STR, 0);
}

uint32_t NosTubes::get_single_digit_bit(int num, int pos) {
  switch (num) {
    case 0:
      switch (pos) {
        case 0: return 1UL << 9;
        case 1: return 1UL << 19;
        case 2: return 1UL << 31;
        default: return 0;
      }
    default:
      switch (pos) {
        case 0: return 1UL << (num - 1);
        case 1: return 1UL << (num - 1 + 10);
        case 2: return 1UL << (num - 1 + 22);
        default: return 0;
      }
  }
}

uint32_t NosTubes::get_3_digits(int d1, int d2, int d3) {
  return get_single_digit_bit(d1, 0) | get_single_digit_bit(d2, 1) | get_single_digit_bit(d3, 2);
}

void NosTubes::shift_out_32(uint32_t data) {
  for (int i = 31; i >= 0; i--) {
    gpio_set_level(PIN_DATA, (data >> i) & 1);
    gpio_set_level(PIN_CLK, 1);
    esp_rom_delay_us(1);
    gpio_set_level(PIN_CLK, 0);
  }
}

void NosTubes::update(esphome::ESPTime time_now, bool enabled, float brightness, esphome::output::FloatOutput *tubes_en) {
  int hours = time_now.hour;
  int minutes = time_now.minute;
  int seconds = time_now.second;

  bool is_rolling_time = (minutes % 10 == 9 && seconds == 59);

  if (is_rolling_time && !m_was_rolling) {
    m_second_59_start_ms = esphome::millis();
  }
  m_was_rolling = is_rolling_time;

  std::array<int, 6> digits = {
    hours / 10,
    hours % 10,
    minutes / 10,
    minutes % 10,
    seconds / 10,
    seconds % 10
  };

  if (is_rolling_time) {
    // Slot machine odometer rolling effect every 10 minutes (xx:x9:59)
    uint32_t elapsed = esphome::millis() - m_second_59_start_ms;
    int step = (elapsed / 100) % 10;
    for (int &digit : digits) {
      digit = (digit + step) % 10;
    }
  }

  bool tubes_need_update = (digits != m_last_digits ||
                            enabled != m_last_enabled ||
                            std::abs(brightness - m_last_brightness) >= 0.01f);

  if (tubes_need_update) {
    m_last_digits = digits;
    m_last_enabled = enabled;
    m_last_brightness = brightness;

    if (enabled) {
      // Turn off EN before shift to prevent ghosting
      tubes_en->set_level(0.0f);

      // Shift data (64 bits total)
      shift_out_32(get_3_digits(digits[3], digits[4], digits[5])); // Last 3 digits: min_1, sec_10, sec_1
      shift_out_32(get_3_digits(digits[0], digits[1], digits[2])); // First 3 digits: hour_10, hour_1, min_10
      strobe();

      // Restore EN to active brightness
      tubes_en->set_level(brightness);
    } else {
      tubes_en->set_level(0.0f);
    }
  }
}

} // namespace nosclock
