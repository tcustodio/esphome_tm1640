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


def parse_font(source: Path) -> dict[str, tuple[int, int, int, int, int]]:
    text = source.read_text(encoding="utf-8")
    start = text.find("static const uint8_t TM1640_MATRIX_FONT[][5]")
    if start < 0:
        raise ValueError("TM1640_MATRIX_FONT not found")

    table_start = text.find("{", start)
    table_end = text.find("};", table_start)
    table = text[table_start:table_end]

    entries = re.findall(
        r"\{([^{}]+)\}\s*,?\s*//\s*\((\d+)\)\s*(.*)",
        table,
    )
    if not entries:
        raise ValueError("No font entries found")

    font = {}
    for values_text, ascii_text, comment in entries:
        ascii_number = int(ascii_text)
        values = [int(value, 16) for value in re.findall(r"0x([0-9A-Fa-f]{2})", values_text)]
        if len(values) != 5:
            raise ValueError(f"Glyph {ascii_number} has {len(values)} columns")

        font[chr(ascii_number)] = tuple(values)

    degree_match = re.search(
        r"static\s+const\s+uint8_t\s+TM1640_DEGREE_GLYPH\[5\]\s*="
        r"\s*\{([^{}]+)\}",
        text,
    )
    if degree_match:
        values = [
            int(value, 16)
            for value in re.findall(r"0x([0-9A-Fa-f]{2})", degree_match.group(1))
        ]
        if len(values) == 5:
            font["\u007F"] = tuple(values)

    return font


def glyph_width(columns: tuple[int, int, int, int, int]) -> int:
    for column in range(4, -1, -1):
        if columns[column] != 0:
            return column + 1
    return 0


def print_glyph(character: str, columns: tuple[int, int, int, int, int]) -> None:
    width = glyph_width(columns)
    print(f"{character!r} - {width}x8")
    for row in range(8):
        line = "".join(
            "#" if columns[column] & (1 << row) else "."
            for column in range(width)
        )
        print(f"{line}")
    print()


def print_text(text: str, font: dict[str, tuple[int, int, int, int, int]]) -> None:
    glyphs = []
    for character in text:
        lookup = "\u007F" if character in ("º", "°") else character
        lookup = "\\" if lookup == "\\" else lookup
        if lookup not in font:
            raise KeyError(f"No font glyph for {character!r}")
        glyphs.append((character, font[lookup]))

    if not glyphs:
        return

    widths = [glyph_width(columns) for _, columns in glyphs]
    total_width = sum(widths) + len(glyphs) - 1
    print(f"Text: {text!r} ({total_width} columns)")

    for row in range(8):
        rendered = []
        for index, (_, columns) in enumerate(glyphs):
            width = widths[index]
            rendered.append(
                "".join(
                    "#" if columns[column] & (1 << row) else "."
                    for column in range(width)
                )
            )
            if index + 1 < len(glyphs):
                rendered.append("  ")
        print("".join(rendered))
    print()


def main() -> None:
    parser = argparse.ArgumentParser(description="Decode TM1640 5x7 ASCII font bitmaps")
    parser.add_argument("--source", type=Path, default=DEFAULT_SOURCE)
    parser.add_argument("--char", dest="characters", action="append")
    parser.add_argument("--text")
    parser.add_argument("--all", action="store_true")
    args = parser.parse_args()

    font = parse_font(args.source)

    if args.text:
        print_text(args.text, font)
        return

    characters = args.characters or list("ABCDEFGHIJKLMNOPQRSTUVWXYZ")
    if args.all:
        characters = [chr(ascii_number) for ascii_number in range(32, 127)]

    for character in characters:
        lookup = "\u007F" if character in ("º", "°") else character
        lookup = "\\" if lookup == "\\" else lookup
        if lookup not in font:
            print(f"No font glyph for {character!r}")
            continue
        print_glyph(character, font[lookup])


if __name__ == "__main__":
    main()
