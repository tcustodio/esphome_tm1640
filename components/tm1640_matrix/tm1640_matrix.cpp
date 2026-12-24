#include "tm1640_matrix.h"

#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

#include <cctype>
#include <cstring>
#include <utility>

namespace esphome {
namespace tm1640 {

static const char *const TAG = "display.tm1640_matrix";

// 5x7 ASCII font. Columns are stored left-to-right; bit zero is the top row.
static const uint8_t TM1640_MATRIX_FONT[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, // (32) space
    {0x5F,0x00,0x00,0x00,0x00}, // (33) !
    {0x07,0x00,0x07,0x00,0x00}, // (34) "
    {0x14,0x7F,0x14,0x7F,0x14}, // (35) #
    {0x24,0x2A,0x7F,0x2A,0x12}, // (36) $
    {0x26,0x16,0x08,0x34,0x32}, // (37) %
    {0x36,0x49,0x55,0x22,0x50}, // (38) &
    {0x07,0x00,0x00,0x00,0x00}, // (39) '
    {0x1C,0x22,0x41,0x00,0x00}, // (40) (
    {0x41,0x22,0x1C,0x00,0x00}, // (41) )
    {0x14,0x08,0x3E,0x08,0x14}, // (42) *
    {0x08,0x08,0x3E,0x08,0x08}, // (43) +
    {0x80,0x40,0x00,0x00,0x00}, // (44) ,
    {0x08,0x08,0x08,0x08,0x08}, // (45) -
    {0x00,0x40,0x00,0x00,0x00}, // (46) .
    {0x20,0x10,0x08,0x04,0x02}, // (47) /
    {0x3E,0x51,0x49,0x45,0x3E}, // (48) 0
    {0x00,0x42,0x7F,0x40,0x00}, // (49) 1
    {0x42,0x61,0x51,0x49,0x46}, // (50) 2
    {0x21,0x41,0x45,0x4B,0x31}, // (51) 3
    {0x18,0x14,0x12,0x7F,0x10}, // (52) 4
    {0x27,0x45,0x45,0x45,0x39}, // (53) 5
    {0x3C,0x4A,0x49,0x49,0x30}, // (54) 6
    {0x01,0x71,0x09,0x05,0x03}, // (55) 7
    {0x36,0x49,0x49,0x49,0x36}, // (56) 8
    {0x06,0x49,0x49,0x29,0x1E}, // (57) 9
    {0x00,0x36,0x36,0x00,0x00}, // (58) :
    {0x00,0x56,0x36,0x00,0x00}, // (59) ;
    {0x08,0x14,0x22,0x41,0x00}, // (60) <
    {0x14,0x14,0x14,0x14,0x14}, // (61) =
    {0x00,0x41,0x22,0x14,0x08}, // (62) >
    {0x02,0x01,0x51,0x09,0x06}, // (63) ?
    {0x32,0x49,0x79,0x41,0x3E}, // (64) @
    {0x7E,0x11,0x11,0x11,0x7E}, // (65) A
    {0x7F,0x49,0x49,0x49,0x36}, // (66) B
    {0x3E,0x41,0x41,0x41,0x22}, // (67) C
    {0x7F,0x41,0x41,0x22,0x1C}, // (68) D
    {0x7F,0x49,0x49,0x49,0x41}, // (69) E
    {0x7F,0x09,0x09,0x09,0x01}, // (70) F
    {0x3E,0x41,0x49,0x49,0x7A}, // (71) G
    {0x7F,0x08,0x08,0x08,0x7F}, // (72) H
    {0x00,0x41,0x7F,0x41,0x00}, // (73) I
    {0x20,0x40,0x41,0x3F,0x01}, // (74) J
    {0x7F,0x08,0x14,0x22,0x41}, // (75) K
    {0x7F,0x40,0x40,0x40,0x40}, // (76) L
    {0x7F,0x02,0x0C,0x02,0x7F}, // (77) M
    {0x7F,0x04,0x08,0x10,0x7F}, // (78) N
    {0x3E,0x41,0x41,0x41,0x3E}, // (79) O
    {0x7F,0x09,0x09,0x09,0x06}, // (80) P
    {0x3E,0x41,0x51,0x21,0x5E}, // (81) Q
    {0x7F,0x09,0x19,0x29,0x46}, // (82) R
    {0x46,0x49,0x49,0x49,0x31}, // (83) S
    {0x01,0x01,0x7F,0x01,0x01}, // (84) T
    {0x3F,0x40,0x40,0x40,0x3F}, // (85) U
    {0x1F,0x20,0x40,0x20,0x1F}, // (86) V
    {0x7F,0x20,0x10,0x20,0x7F}, // (87) W
    {0x63,0x14,0x08,0x14,0x63}, // (88) X
    {0x03,0x04,0x78,0x04,0x03}, // (89) Y
    {0x61,0x51,0x49,0x45,0x43}, // (90) Z
    {0x00,0x41,0x7F,0x41,0x00}, // (91) [
    {0x02,0x04,0x08,0x10,0x20}, // (92) backslash
    {0x00,0x41,0x7F,0x41,0x00}, // (93) ]
    {0x04,0x02,0x01,0x02,0x04}, // (94) ^
    {0x40,0x40,0x40,0x40,0x40}, // (95) _
    {0x00,0x01,0x02,0x04,0x00}, // (96) `
    {0x20,0x54,0x54,0x54,0x78}, // (97) a
    {0x7F,0x48,0x44,0x44,0x38}, // (98) b
    {0x38,0x44,0x44,0x44,0x20}, // (99) c
    {0x38,0x44,0x44,0x48,0x7F}, // (100) d
    {0x38,0x54,0x54,0x54,0x18}, // (101) e
    {0x08,0x7E,0x09,0x01,0x02}, // (102) f
    {0x0C,0x52,0x52,0x52,0x3E}, // (103) g
    {0x7F,0x08,0x04,0x04,0x78}, // (104) h
    {0x00,0x44,0x7D,0x40,0x00}, // (105) i
    {0x20,0x40,0x44,0x3D,0x00}, // (106) j
    {0x7F,0x10,0x28,0x44,0x00}, // (107) k
    {0x00,0x41,0x7F,0x40,0x00}, // (108) l
    {0x7C,0x04,0x18,0x04,0x78}, // (109) m
    {0x7C,0x08,0x04,0x04,0x78}, // (110) n
    {0x38,0x44,0x44,0x44,0x38}, // (111) o
    {0x7C,0x14,0x14,0x14,0x08}, // (112) p
    {0x08,0x14,0x14,0x18,0x7C}, // (113) q
    {0x7C,0x08,0x04,0x04,0x08}, // (114) r
    {0x48,0x54,0x54,0x54,0x20}, // (115) s
    {0x04,0x3F,0x44,0x40,0x20}, // (116) t
    {0x3C,0x40,0x40,0x20,0x7C}, // (117) u
    {0x1C,0x20,0x40,0x20,0x1C}, // (118) v
    {0x3C,0x40,0x30,0x40,0x3C}, // (119) w
    {0x44,0x28,0x10,0x28,0x44}, // (120) x
    {0x0C,0x50,0x50,0x50,0x3C}, // (121) y
    {0x44,0x64,0x54,0x4C,0x44}, // (122) z
    {0x08,0x36,0x41,0x00,0x00}, // (123) {
    {0x00,0x00,0x7F,0x00,0x00}, // (124) |
    {0x00,0x41,0x36,0x08,0x00}, // (125) }
    {0x10,0x08,0x08,0x10,0x08}, // (126) ~
};

static const uint8_t TM1640_SMILE[] =
    {0x3C,0x42,0xA5,0x81,0xA5,0x99,0x42,0x3C};
static const uint8_t TM1640_SAD[] =
    {0x3C,0x42,0xA5,0x81,0x99,0xA5,0x42,0x3C};
static const uint8_t TM1640_HEART[] =
    {0x00,0x66,0xFF,0xFF,0x7E,0x3C,0x18,0x00};

void TM1640Matrix::setup() {
  ESP_LOGCONFIG(TAG, "Setting up TM1640 matrix...");
  this->setup_pins_();
  this->display();
}

void TM1640Matrix::setup_pins_() {
  this->clk_pin_->setup();
  this->clk_pin_->digital_write(HIGH);
  this->dio_pin_->setup();
  this->dio_pin_->digital_write(HIGH);
}

void TM1640Matrix::dump_config() {
  ESP_LOGCONFIG(TAG, "TM1640 Matrix:");
  ESP_LOGCONFIG(TAG, "  Intensity: %u", this->intensity_);
  ESP_LOGCONFIG(TAG, "  Scroll interval: %ums", this->scroll_interval_);
  ESP_LOGCONFIG(TAG, "  Orientation: %u deg", this->orientation_);
  LOG_PIN("  CLK Pin: ", this->clk_pin_);
  LOG_PIN("  DIO Pin: ", this->dio_pin_);
  LOG_UPDATE_INTERVAL(this);
}

float TM1640Matrix::get_setup_priority() const { return setup_priority::PROCESSOR; }

void TM1640Matrix::update() {
  if (this->writer_.has_value())
    (*this->writer_)(*this);
  if (this->mode_ == DisplayMode::SCROLL)
    this->advance_scroll_();
  this->display();
}

void TM1640Matrix::clear() {
  for (uint8_t &row : this->buffer_)
    row = 0;
}

void TM1640Matrix::dot(uint8_t x, uint8_t y, bool draw) {
  x &= 0x07;
  y &= 0x07;
  if (draw)
    this->buffer_[y] |= (1 << x);
  else
    this->buffer_[y] &= ~(1 << x);
  this->mode_ = DisplayMode::STATIC;
}

void TM1640Matrix::set_row(uint8_t y, uint8_t pixels) {
  if (y < 8)
    this->buffer_[y] = pixels;
  this->mode_ = DisplayMode::STATIC;
}

void TM1640Matrix::set_buffer(const uint8_t *data, size_t length) {
  for (size_t i = 0; i < 8; i++)
    this->buffer_[i] = i < length ? data[i] : 0;
  this->mode_ = DisplayMode::STATIC;
}

void TM1640Matrix::set_bitmap(const uint8_t *bitmap) {
  this->set_buffer(bitmap, 8);
}

void TM1640Matrix::smile() { this->set_bitmap(TM1640_SMILE); }
void TM1640Matrix::sad() { this->set_bitmap(TM1640_SAD); }
void TM1640Matrix::heart() { this->set_bitmap(TM1640_HEART); }
void TM1640Matrix::stop_scroll() { this->mode_ = DisplayMode::STATIC; }

size_t TM1640Matrix::text_width_(const std::string &text) const {
  if (text.empty())
    return 0;

  size_t width = 0;
  for (size_t i = 0; i < text.size(); i++) {
    unsigned char c = static_cast<unsigned char>(text[i]);
    unsigned char next = i + 1 < text.size()
                             ? static_cast<unsigned char>(text[i + 1])
                             : 0;
    uint8_t glyph_width = this->glyph_width_(text[i]);

    width += glyph_width + 1;

    if (c == '1' && (next >= '0' && next <= '9'))
      width--;
  }
  return width;
}

uint8_t TM1640Matrix::glyph_column_(char character, uint8_t column) const {
  if (character == '\x7F') {
    static const uint8_t degree_glyph[5] = {0x06, 0x09, 0x09, 0x06, 0x00};
    return column < 5 ? degree_glyph[column] : 0;
  }

  unsigned char index = static_cast<unsigned char>(character);
  if (index < ' ' || index > '~')
    index = ' ';
  index -= ' ';
  if (column < 5)
    return TM1640_MATRIX_FONT[index][column];
  return 0;
}

uint8_t TM1640Matrix::glyph_width_(char character) const {
  unsigned char c = static_cast<unsigned char>(character);

  if (c == '\x7F' || c == '.' || c == ',' || c == ':' || c == ';')
    return 2;
  if (c == ' ' || c == '!' || c == '\'' || c == '|' || c == 'l' ||
      c == 'i' || c == 'I' || c == 'j')
    return 2;
  if (c == '1')
    return 3;

  if (c >= ' ' && c <= '~') {
    unsigned char index = c - ' ';
    for (int column = 4; column >= 0; column--) {
      if (TM1640_MATRIX_FONT[index][column] != 0)
        return static_cast<uint8_t>(column + 1);
    }
  }

  return 1;
}

bool TM1640Matrix::glyph_has_descender_(char character, uint8_t glyph_column) const {
  switch (character) {
    case ',':
      return glyph_column == 1;
    case ';':
      return glyph_column == 1;
    case 'g':
      return glyph_column >= 1 && glyph_column <= 3;
    case 'j':
      return glyph_column == 1;
    case 'p':
      return glyph_column == 0;
    case 'q':
      return glyph_column == 3;
    case 'y':
      return glyph_column >= 1 && glyph_column <= 3;
    default:
      return false;
  }
}

std::string TM1640Matrix::normalize_text_(const std::string &text) const {
  std::string result;
  result.reserve(text.size());

  for (size_t i = 0; i < text.size();) {
    unsigned char c = static_cast<unsigned char>(text[i]);

    if (c >= 0xC2 && c <= 0xDF && i + 1 < text.size()) {
      unsigned char c2 = static_cast<unsigned char>(text[i + 1]);
      uint16_t codepoint = ((c & 0x1F) << 6) | (c2 & 0x3F);
      char replacement = '\0';

      switch (codepoint) {
        case 0x00BA:
        case 0x00B0:
          replacement = '\x7F';
          break;
        case 0x00C0:
        case 0x00C1:
        case 0x00C2:
        case 0x00C3:
        case 0x00C4:
        case 0x00E0:
        case 0x00E1:
        case 0x00E2:
        case 0x00E3:
        case 0x00E4:
          replacement = (codepoint >= 0x00E0) ? 'a' : 'A';
          break;
        case 0x00C7:
        case 0x00E7:
          replacement = (codepoint == 0x00C7) ? 'C' : 'c';
          break;
        case 0x00C8:
        case 0x00C9:
        case 0x00CA:
        case 0x00CB:
        case 0x00E8:
        case 0x00E9:
        case 0x00EA:
        case 0x00EB:
          replacement = (codepoint >= 0x00E8) ? 'e' : 'E';
          break;
        case 0x00CC:
        case 0x00CD:
        case 0x00CE:
        case 0x00CF:
        case 0x00EC:
        case 0x00ED:
        case 0x00EE:
        case 0x00EF:
          replacement = (codepoint >= 0x00EC) ? 'i' : 'I';
          break;
        case 0x00D2:
        case 0x00D3:
        case 0x00D4:
        case 0x00D5:
        case 0x00D6:
        case 0x00F2:
        case 0x00F3:
        case 0x00F4:
        case 0x00F5:
        case 0x00F6:
          replacement = (codepoint >= 0x00F2) ? 'o' : 'O';
          break;
        case 0x00D9:
        case 0x00DA:
        case 0x00DB:
        case 0x00DC:
        case 0x00F9:
        case 0x00FA:
        case 0x00FB:
        case 0x00FC:
          replacement = (codepoint >= 0x00F9) ? 'u' : 'U';
          break;
        default:
          break;
      }

      if (replacement != '\0')
        result.push_back(replacement);
      i += 2;
      continue;
    }

    if (c >= 0x80) {
      i++;
      while (i < text.size() && (static_cast<unsigned char>(text[i]) & 0xC0) == 0x80)
        i++;
      continue;
    }

    result.push_back(text[i]);
    i++;
  }

  return result;
}

void TM1640Matrix::scroll(const char *text) {
  if (text == nullptr)
    text = "";

  std::string new_text = this->normalize_text_(std::string(text));
  if (new_text != this->scroll_text_) {
    this->scroll_text_ = std::move(new_text);
    this->scroll_offset_ = 0;
  }

  this->mode_ = DisplayMode::SCROLL;
  this->scroll_width_ = this->text_width_(this->scroll_text_) + 16;
  this->render_scroll_();
}

void TM1640Matrix::advance_scroll_() {
  uint32_t now = millis();
  if (now - this->last_scroll_ms_ < this->scroll_interval_)
    return;

  this->last_scroll_ms_ = now;
  if (this->scroll_width_ == 0)
    return;

  this->scroll_offset_++;
  if (this->scroll_offset_ >= this->scroll_width_)
    this->scroll_offset_ = 0;

  this->render_scroll_();
}

void TM1640Matrix::render_scroll_() {
  this->clear();
  if (this->scroll_text_.empty())
    return;

  size_t text_width = this->text_width_(this->scroll_text_);
  for (uint8_t x = 0; x < 8; x++) {
    size_t source = this->scroll_offset_ + x;
    if (source < 8 || source >= 8 + text_width)
      continue;

    size_t text_column = source - 8;
    size_t character_offset = 0;

    for (size_t character_index = 0; character_index < this->scroll_text_.size(); character_index++) {
      char character = this->scroll_text_[character_index];
      unsigned char c = static_cast<unsigned char>(character);
      unsigned char next = character_index + 1 < this->scroll_text_.size()
                               ? static_cast<unsigned char>(this->scroll_text_[character_index + 1])
                               : 0;
      uint8_t glyph_width = this->glyph_width_(character);

      size_t advance = glyph_width + 1;
      if ((c == '1' && (next >= '0' && next <= '9')))
        advance--;

      if (text_column >= character_offset && text_column < character_offset + glyph_width) {
        uint8_t glyph_column = text_column - character_offset;
        uint8_t pixels = this->glyph_column_(character, glyph_column);

        for (uint8_t y = 0; y < 7; y++) {
          if (pixels & (1 << y))
            this->buffer_[y] |= (1 << (7 - x));
        }

        if (this->glyph_has_descender_(character, glyph_column))
          this->buffer_[7] |= (1 << (7 - x));
        break;
      }

      character_offset += advance;
      if (text_column < character_offset)
        break;
    }
  }
}

void TM1640Matrix::bit_delay_() {
  delayMicroseconds(100);
}

void TM1640Matrix::start_() {
  this->clk_pin_->digital_write(HIGH);
  this->dio_pin_->digital_write(HIGH);
  this->bit_delay_();
  this->dio_pin_->digital_write(LOW);
  this->bit_delay_();
  this->clk_pin_->digital_write(LOW);
  this->bit_delay_();
}

void TM1640Matrix::stop_() {
  this->dio_pin_->digital_write(LOW);
  this->bit_delay_();
  this->clk_pin_->digital_write(HIGH);
  this->bit_delay_();
  this->dio_pin_->digital_write(HIGH);
  this->bit_delay_();
}

void TM1640Matrix::send_byte_(uint8_t byte) {
  for (uint8_t i = 0; i < 8; i++) {
    this->clk_pin_->digital_write(LOW);
    this->dio_pin_->digital_write((byte & 0x01) ? HIGH : LOW);
    this->bit_delay_();
    this->clk_pin_->digital_write(HIGH);
    this->bit_delay_();
    byte >>= 1;
  }
  this->clk_pin_->digital_write(LOW);
  this->bit_delay_();
}

void TM1640Matrix::display() {
  this->start_();
  this->send_byte_(0x44);
  this->stop_();

  for (uint8_t row = 0; row < 8; row++) {
    this->start_();
    this->send_byte_(0xC0 | row);

    uint8_t physical_row = 0;
    for (uint8_t column = 0; column < 8; column++) {
      uint8_t logical_x;
      uint8_t logical_y;
      switch (this->orientation_) {
        case 90:
          logical_x = row;
          logical_y = 7 - column;
          break;
        case 180:
          logical_x = 7 - column;
          logical_y = 7 - row;
          break;
        case 270:
          logical_x = 7 - row;
          logical_y = column;
          break;
        default:
          logical_x = column;
          logical_y = row;
          break;
      }
      if (this->buffer_[logical_y] & (1 << logical_x))
        physical_row |= (1 << column);
    }

    this->send_byte_(physical_row);
    this->stop_();
  }

  this->start_();
  this->send_byte_(0x88 | (this->intensity_ & 0x07));
  this->stop_();
}

}  // namespace tm1640
}  // namespace esphome
