# /// script
# requires-python = ">=3.10"
# dependencies = ["freetype-py==2.5.1", "pillow>=10"]
# ///
"""Draws the smoothed digits of the clock into common/images.

Usage: uv run scripts/make_digits.py

Pebble draws fonts without antialiasing, so the clock uses a picture of its digits instead. Run
this again after changing the font or a constant below, then copy the constants and the printed
advances to common/c/clock.c.
"""

from dataclasses import dataclass
from itertools import pairwise
from pathlib import Path

import freetype
from PIL import Image

COMMON = Path(__file__).resolve().parent.parent / "common"
FONT = COMMON / "fonts" / "Rajdhani-Bold.ttf"

GLYPHS = "0123456789:"
# Where the pen starts in a cell: some digits reach a little left of it.
ORIGIN_X = 4

# FreeType measures in 1/64 px.
UNIT = 64
# Shorter straight edges belong to rounded corners, which should stay free.
MIN_EDGE = 5 * UNIT
# Pebble has four levels of transparency.
MAX_LEVEL = 3


@dataclass(frozen=True)
class Sheet:
    """A picture of all the glyphs, side by side in cells of the same size."""

    file_name: str
    font_size: int
    cell_width: int
    cell_height: int
    baseline: int


SHEETS = [
    Sheet("digits.png", font_size=88, cell_width=56, cell_height=60, baseline=58),
    Sheet("digits_large.png", font_size=100, cell_width=64, cell_height=68, baseline=66),
]


def snapped_positions(
    points: list[tuple[int, int]], contour_ends: list[int], axis: int
) -> dict[int, int]:
    """Maps the straight edges and the extremes along an axis to the nearest whole pixel."""
    positions = {point[axis] for point in points}
    edges = {min(positions), max(positions)}
    start = 0
    for end in contour_ends:
        contour = points[start : end + 1]
        start = end + 1
        for a, b in pairwise([*contour, contour[0]]):
            if a[axis] == b[axis] and abs(a[1 - axis] - b[1 - axis]) >= MIN_EDGE:
                edges.add(a[axis])
    return {edge: round(edge / UNIT) * UNIT for edge in sorted(edges)}


def snap(position: int, snapped: dict[int, int]) -> int:
    """Moves a position with the edges around it, in proportion to its distance from each."""
    edges = list(snapped)
    for low, high in pairwise(edges):
        if low <= position <= high:
            stretch = (snapped[high] - snapped[low]) / (high - low)
            return round(snapped[low] + (position - low) * stretch)
    raise ValueError(f"{position} is outside the outline")


def draw_glyph(face: freetype.Face, glyph: str, sheet: Sheet) -> tuple[Image.Image, int]:
    """Returns the cell of a glyph, as levels of opacity, and the advance to the next one."""
    face.load_char(glyph, freetype.FT_LOAD_TARGET_MONO)
    slot = face.glyph
    advance = slot.advance.x // UNIT

    # Straight edges on whole pixels stay sharp: only curves and slopes are smoothed.
    points = slot.outline.points
    columns = snapped_positions(points, slot.outline.contours, 0)
    rows = snapped_positions(points, slot.outline.contours, 1)
    # freetype-py only gives copies of the points, so this writes to the outline it wraps.
    outline = slot._FT_GlyphSlot.contents.outline
    for index, (x, y) in enumerate(points):
        outline.points[index].x = snap(x, columns)
        outline.points[index].y = snap(y, rows)
    slot.render(freetype.FT_RENDER_MODE_NORMAL)

    bitmap = slot.bitmap
    left, top = ORIGIN_X + slot.bitmap_left, sheet.baseline - slot.bitmap_top
    right, bottom = left + bitmap.width, top + bitmap.rows
    if left < 0 or top < 0 or right > sheet.cell_width or bottom > sheet.cell_height:
        raise SystemExit(f"'{glyph}' does not fit in its cell: change {sheet}")
    cell = Image.new("P", (sheet.cell_width, sheet.cell_height), 0)
    for y in range(bitmap.rows):
        for x in range(bitmap.width):
            coverage = bitmap.buffer[y * bitmap.pitch + x]
            cell.putpixel((left + x, top + y), round(coverage * MAX_LEVEL / 255))
    return cell, advance


def draw_sheet(face: freetype.Face, sheet: Sheet) -> list[int]:
    """Writes the picture of a sheet and returns the advance of each glyph."""
    face.set_pixel_sizes(0, sheet.font_size)
    picture = Image.new("P", (sheet.cell_width * len(GLYPHS), sheet.cell_height), 0)
    picture.putpalette([255] * 3 * (MAX_LEVEL + 1))
    advances = []
    for index, glyph in enumerate(GLYPHS):
        cell, advance = draw_glyph(face, glyph, sheet)
        picture.paste(cell, (index * sheet.cell_width, 0))
        advances.append(advance)

    opacities = bytes(level * 255 // MAX_LEVEL for level in range(MAX_LEVEL + 1))
    picture.save(COMMON / "images" / sheet.file_name, transparency=opacities, bits=2)
    return advances


def main() -> None:
    """Writes the sheets and prints their advances."""
    face = freetype.Face(str(FONT))
    for sheet in SHEETS:
        advances = draw_sheet(face, sheet)
        print(f"{sheet.file_name} advances: {', '.join(map(str, advances))}")


if __name__ == "__main__":
    main()
