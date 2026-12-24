# /// script
# requires-python = ">=3.10"
# dependencies = ["freetype-py==2.5.1", "pillow>=10"]
# ///
"""Draws the smoothed digits of the clock into common/images/digits.png.

Usage: uv run scripts/make_digits.py

Pebble draws fonts without antialiasing, so the clock uses a picture of its digits instead. Run
this again after changing the font or a constant below, then copy the constants and the printed
advances to common/c/clock.c.
"""

from itertools import pairwise
from pathlib import Path

import freetype
from PIL import Image

COMMON = Path(__file__).resolve().parent.parent / "common"
FONT = COMMON / "fonts" / "Rajdhani-Bold.ttf"
SHEET = COMMON / "images" / "digits.png"

FONT_SIZE = 88
GLYPHS = "0123456789:"
CELL_WIDTH = 56
CELL_HEIGHT = 60
# Where the pen starts in a cell: some digits reach a little left of it.
ORIGIN_X = 4
BASELINE = 58

# FreeType measures in 1/64 px.
UNIT = 64
# Shorter straight edges belong to rounded corners, which should stay free.
MIN_EDGE = 5 * UNIT
# Pebble has four levels of transparency.
MAX_LEVEL = 3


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


def draw_glyph(face: freetype.Face, glyph: str) -> tuple[Image.Image, int]:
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
    left, top = ORIGIN_X + slot.bitmap_left, BASELINE - slot.bitmap_top
    if left < 0 or top < 0 or left + bitmap.width > CELL_WIDTH or top + bitmap.rows > CELL_HEIGHT:
        raise SystemExit(f"'{glyph}' does not fit in its cell: change the cell constants")
    cell = Image.new("P", (CELL_WIDTH, CELL_HEIGHT), 0)
    for y in range(bitmap.rows):
        for x in range(bitmap.width):
            coverage = bitmap.buffer[y * bitmap.pitch + x]
            cell.putpixel((left + x, top + y), round(coverage * MAX_LEVEL / 255))
    return cell, advance


def main() -> None:
    """Writes the sheet and prints the advances."""
    face = freetype.Face(str(FONT))
    face.set_pixel_sizes(0, FONT_SIZE)
    sheet = Image.new("P", (CELL_WIDTH * len(GLYPHS), CELL_HEIGHT), 0)
    sheet.putpalette([255] * 3 * (MAX_LEVEL + 1))
    advances = []
    for index, glyph in enumerate(GLYPHS):
        cell, advance = draw_glyph(face, glyph)
        sheet.paste(cell, (index * CELL_WIDTH, 0))
        advances.append(advance)

    SHEET.parent.mkdir(exist_ok=True)
    opacities = bytes(level * 255 // MAX_LEVEL for level in range(MAX_LEVEL + 1))
    sheet.save(SHEET, transparency=opacities, bits=2)
    print(f"{SHEET}\nadvances: {', '.join(map(str, advances))}")


if __name__ == "__main__":
    main()
