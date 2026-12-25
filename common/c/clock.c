#include "clock.h"

// Pebble draws fonts without antialiasing, so the digits come from a picture.
// These values come from scripts/make_digits.py.
#define ORIGIN_X 4
#define DIGIT_TOP 1

typedef struct {
  GSize cell;
  uint8_t advances[11];
} DigitSheet;

static const DigitSheet SMALL = {{56, 60}, {47, 29, 43, 45, 48, 45, 46, 38, 48, 46, 18}};
static const DigitSheet LARGE = {{64, 68}, {54, 33, 49, 51, 54, 51, 53, 43, 54, 53, 20}};

static GBitmap *s_digits;
static const DigitSheet *s_sheet;

// The colon follows the 9, in ASCII as in the picture.
static int prv_glyph_index(char glyph) {
  return glyph - '0';
}

void clock_load(void) {
  s_digits = gbitmap_create_with_resource(RESOURCE_ID_DIGITS);
  // Each face names its picture in package.json; only the height of the cells tells them apart.
  s_sheet = gbitmap_get_bounds(s_digits).size.h == LARGE.cell.h ? &LARGE : &SMALL;
}

void clock_unload(void) {
  gbitmap_destroy(s_digits);
}

void clock_draw(GContext *ctx, const char *text, GColor color, int center_x, int top) {
  // Each entry of the palette is a level of opacity.
  GColor *palette = gbitmap_get_palette(s_digits);
  for (int i = 0; i < 4; i++) {
    palette[i] = (GColor){.a = palette[i].a, .r = color.r, .g = color.g, .b = color.b};
  }

  int width = 0;
  for (const char *glyph = text; *glyph; glyph++) {
    width += s_sheet->advances[prv_glyph_index(*glyph)];
  }

  const GSize cell = s_sheet->cell;
  int x = center_x - (width + 1) / 2;
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  for (const char *glyph = text; *glyph; glyph++) {
    const int index = prv_glyph_index(*glyph);
    gbitmap_set_bounds(s_digits, GRect(index * cell.w, 0, cell.w, cell.h));
    graphics_draw_bitmap_in_rect(ctx, s_digits,
                                 GRect(x - ORIGIN_X, top - DIGIT_TOP, cell.w, cell.h));
    x += s_sheet->advances[index];
  }
}
