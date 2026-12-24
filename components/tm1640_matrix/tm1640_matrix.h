#pragma once

#include "esphome/core/component.h"
#include "esphome/core/hal.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

namespace esphome {
namespace tm1640 {

class TM1640Matrix;

using tm1640_matrix_writer_t = std::function<void(TM1640Matrix &)>;

class TM1640Matrix : public PollingComponent {
 public:
  void setup() override;
  void dump_config() override;
  void update() override;
  float get_setup_priority() const override;

  void set_clk_pin(GPIOPin *pin) { this->clk_pin_ = pin; }
  void set_dio_pin(GPIOPin *pin) { this->dio_pin_ = pin; }
  void set_intensity(uint8_t intensity) { this->intensity_ = intensity & 0x07; }
  void set_scroll_interval(uint32_t interval) { this->scroll_interval_ = interval; }
  void set_orientation(uint16_t orientation) { this->orientation_ = orientation % 360; }
  void set_writer(tm1640_matrix_writer_t &&writer) { this->writer_ = writer; }

  void clear();
  void dot(uint8_t x, uint8_t y, bool draw = true);
  void set_row(uint8_t y, uint8_t pixels);
  void set_buffer(const uint8_t *data, size_t length);
  void set_bitmap(const uint8_t *bitmap);
  void smile();
  void sad();
  void heart();
  void scroll(const char *text);
  void stop_scroll();
  void display();

 protected:
  enum class DisplayMode : uint8_t {
    STATIC,
    SCROLL,
  };

  void bit_delay_();
  void setup_pins_();
  void send_byte_(uint8_t byte);
  void start_();
  void stop_();
  void advance_scroll_();
  void render_scroll_();
  size_t text_width_(const std::string &text) const;
  uint8_t glyph_column_(char character, uint8_t column) const;
  uint8_t glyph_width_(char character) const;
  bool glyph_has_descender_(char character, uint8_t glyph_column) const;
  std::string normalize_text_(const std::string &text) const;

  GPIOPin *dio_pin_{nullptr};
  GPIOPin *clk_pin_{nullptr};
  uint8_t intensity_{7};
  uint32_t scroll_interval_{100};
  uint32_t last_scroll_ms_{0};
  uint16_t orientation_{0};
  uint8_t buffer_[8]{0, 0, 0, 0, 0, 0, 0, 0};
  std::string scroll_text_;
  size_t scroll_offset_{0};
  size_t scroll_width_{0};
  DisplayMode mode_{DisplayMode::STATIC};
  optional<tm1640_matrix_writer_t> writer_{};
};

}  // namespace tm1640
}  // namespace esphome
