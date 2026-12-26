#!/usr/bin/env python3

import argparse
import re
from pathlib import Path


DEFAULT_SOURCE = (
    Path(__file__).resolve().parents[1]
    / "components"
    / "tm1640_matrix"
    / "tm1640_matrix.cpp"
)

FONT_START = "static const uint8_t TM1640_MATRIX_FONT[][5]"
DEGREE_PATTERN = re.compile(
    r"static\s+const\s+uint8_t\s+TM1640_DEGREE_GLYPH\[5\]\s*="
    r"\s*\{([^{}]+)\}\s*;",
)
ENTRY_PATTERN = re.compile(
    r"^\s*\{([^{}]+)\},?\s*//\s*\((\d+)\)\s*(.+?)\s*$",
    re.MULTILINE,
)


def parse_source(source: Path) -> tuple[str, dict[int, list[int]], list[str]]:
    text = source.read_text(encoding="utf-8")
    start = text.find(FONT_START)
    if start < 0:
        raise ValueError("TM1640_MATRIX_FONT not found")

    table_start = text.find("{", start)
    table_end = text.find("};", table_start)
    if table_start < 0 or table_end < 0:
        raise ValueError("TM1640_MATRIX_FONT table is incomplete")

    table = text[table_start:table_end]
    font = {}
    lines = table.splitlines()

    for match in ENTRY_PATTERN.finditer(table):
        ascii_number = int(match.group(2))
        values = [
            int(value, 16)
            for value in re.findall(r"0x([0-9A-Fa-f]{2})", match.group(1))
        ]
        if len(values) != 5:
            raise ValueError(f"Glyph {ascii_number} has {len(values)} columns")
        font[ascii_number] = values

    if not font:
        raise ValueError("No font entries found")

    degree_match = DEGREE_PATTERN.search(text)
    if degree_match:
        values = [
            int(value, 16)
            for value in re.findall(r"0x([0-9A-Fa-f]{2})", degree_match.group(1))
        ]
        if len(values) != 5:
            raise ValueError(f"Degree glyph has {len(values)} columns")
        font[127] = values

    return text, font, lines


def parse_columns(row: str) -> list[int] | None:
    parts = row.split("//", 1)
    match = re.match(r"\s*\{([^{}]+)\}", parts[0])
    if not match:
        return None
    values = [
        int(value, 16)
        for value in re.findall(r"0x([0-9A-Fa-f]{2})", match.group(1))
    ]
    return values if len(values) == 5 else None


def find_entry(text: str, ascii_number: int) -> tuple[int, int]:
    start = text.find(FONT_START)
    table_start = text.find("{", start)
    table_end = text.find("};", table_start)
    table = text[table_start:table_end]

    for match in ENTRY_PATTERN.finditer(table):
        if int(match.group(2)) == ascii_number:
            absolute_start = table_start + match.start()
            absolute_end = table_start + match.end()
            return absolute_start, absolute_end

    raise KeyError(f"No font entry for character {chr(ascii_number)!r}")


def format_glyph(values: list[int]) -> str:
    return "{" + ", ".join(f"0x{value:02X}" for value in values) + "}"


def render_glyph(character: str, columns: list[int], cursor_row: int, cursor_column: int) -> None:
    print("\033[H\033[2J", end="")
    print(f"Editing character {character!r} - 5x8 matrix")
    print("Arrows: move  |  Space: toggle  |  S: save  |  C: cancel  |  R: reset")
    print()

    for row in range(8):
        line = []
        for column in range(5):
            lit = columns[column] & (1 << row)
            if row == cursor_row and column == cursor_column:
                line.append("[#]" if lit else "[.]")
            else:
                line.append(" # " if lit else " . ")
        print(" ".join(line))


def read_key() -> str:
    import sys
    import termios
    import tty

    file_descriptor = sys.stdin.fileno()
    previous_settings = termios.tcgetattr(file_descriptor)
    try:
        tty.setraw(file_descriptor)
        key = sys.stdin.read(1)
        if key == "\x1b":
            sequence = sys.stdin.read(2)
            key += sequence
    finally:
        termios.tcsetattr(file_descriptor, termios.TCSADRAIN, previous_settings)
    return key


def edit_glyph(character: str, original: list[int]) -> list[int] | None:
    values = original.copy()
    cursor_row = 0
    cursor_column = 0

    while True:
        render_glyph(character, values, cursor_row, cursor_column)
        key = read_key()

        if key == "\x1b[A":
            cursor_row = max(0, cursor_row - 1)
        elif key == "\x1b[B":
            cursor_row = min(7, cursor_row + 1)
        elif key == "\x1b[D":
            cursor_column = max(0, cursor_column - 1)
        elif key == "\x1b[C":
            cursor_column = min(4, cursor_column + 1)
        elif key in (" ", "\r", "\n"):
            values[cursor_column] ^= 1 << cursor_row
        elif key.lower() == "r":
            values = original.copy()
        elif key.lower() == "s":
            return values
        elif key.lower() == "c" or key == "\x03":
            return None


def save_glyph(source: Path, ascii_number: int, original_comment: str, values: list[int]) -> None:
    text = source.read_text(encoding="utf-8")
    if ascii_number == 127:
        degree_match = DEGREE_PATTERN.search(text)
        if not degree_match:
            raise KeyError("Degree glyph declaration not found")
        replacement = (
            "static const uint8_t TM1640_DEGREE_GLYPH[5] = "
            f"{format_glyph(values)};"
        )
        text = text[:degree_match.start()] + replacement + text[degree_match.end():]
        source.write_text(text, encoding="utf-8")
        return

    absolute_start, absolute_end = find_entry(text, ascii_number)
    entry = text[absolute_start:absolute_end]

    comment_match = re.search(r"//.*$", entry)
    comment = comment_match.group(0) if comment_match else f"// ({ascii_number}) {original_comment}"
    replacement = f"{format_glyph(values)}, {comment}"

    text = text[:absolute_start] + replacement + text[absolute_end:]
    source.write_text(text, encoding="utf-8")


def main() -> None:
    parser = argparse.ArgumentParser(description="Interactively edit a TM1640 font glyph")
    parser.add_argument("character")
    parser.add_argument("--source", type=Path, default=DEFAULT_SOURCE)
    args = parser.parse_args()

    if len(args.character) != 1:
        parser.error("character must be exactly one character")

    character = args.character
    if character in ("º", "°"):
        ascii_number = 127
    else:
        ascii_number = ord(character)
        if not 32 <= ascii_number <= 126:
            parser.error("character must be printable ASCII or º/°")

    source_text, font, _ = parse_source(args.source)
    if ascii_number not in font:
        parser.error(f"No font entry for {character!r}")

    original = font[ascii_number]
    result = edit_glyph(character, original)

    print("\033[H\033[2J", end="")
    if result is None:
        print("Edit cancelled; font unchanged.")
        return

    save_glyph(args.source, ascii_number, character, result)
    print(f"Saved {character!r}: {format_glyph(result)}")


if __name__ == "__main__":
    main()
