# ESPHome TM1640

This external component supports both TM1640 7-segment displays and Wemos-style
8x8 LED matrices.

## 7-segment display

```yaml
display:
  - platform: tm1640
    id: seven_segment
    clk_pin: D6
    dio_pin: D5
    intensity: 3
    length: 16
    lambda: |-
      it.printf("%s", id(message).state.c_str());
```

## 8x8 matrix

The matrix uses the Wemos shield pinout:

- CLK: D5 / GPIO14
- DIN: D7 / GPIO13

```yaml
text_sensor:
  - platform: homeassistant
    id: matrix_message
    entity_id: input_text.matrix_message

display:
  - platform: tm1640_matrix
    id: matrix
    clk_pin: D5
    dio_pin: D7
    intensity: 5
    orientation: 0  # 0, 90, 180, or 270 degrees
    scroll_interval: 100ms
    update_interval: 100ms
    lambda: |-
      it.scroll(id(matrix_message).state.c_str());
```

## Matrix lambda API

```cpp
it.clear();
it.dot(x, y, true);       // Set a pixel. X and Y both range from 0 to 7.
it.dot(x, y, false);      // Clear a pixel.
it.set_row(y, 0xFF);      // Set one row to a bitmap.
it.smile();               // Built-in smile icon.
it.sad();                 // Built-in sad icon.
it.heart();               // Built-in heart icon.
it.scroll("Hello");       // Horizontally scroll text.
it.stop_scroll();
```

The matrix text renderer supports ASCII, `%`, Portuguese/Latin diacritic
characters, `º`, and `°`. Diacritics are converted to their unaccented ASCII
equivalent because the 5×7 font has no accented glyphs. Unsupported Unicode
characters are removed.

Glyphs use variable widths with tracking. Narrow characters such as `1`, `i`,
and `l` reserve less space, while `M`, `W`, `m`, and `w` reserve more.
Characters `g`, `j`, `p`, `q`, `y`, comma, and semicolon can use bottom row 7.

## Debug font bitmaps

Run the font decoder from the repository root:

```bash
python3 tools/debug_font.py --char A --char 1 --char g
python3 tools/debug_font.py --text "19 30%"
python3 tools/debug_font.py --all
```

The 8x8 buffer is a one-byte-per-row bitmap. A custom bitmap can be installed
from a lambda with:

```cpp
static const uint8_t bitmap[8] = {
  0b00111100,
  0b01000010,
  0b10100101,
  0b10000001,
  0b10100101,
  0b10011001,
  0b01000010,
  0b00111100,
};
it.set_bitmap(bitmap);
```
