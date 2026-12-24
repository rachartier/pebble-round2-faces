#include "clock.h"

#include "face_parts.h"

// Pebble draws fonts without antialiasing, so the digits come from a picture.
// These values come from scripts/make_digits.py.
#define CELL_WIDTH 56
#define CELL_HEIGHT 60
#define ORIGIN_X 4
#define DIGIT_TOP 1
static const uint8_t ADVANCES[] = {47, 29, 43, 45, 48, 45, 46, 38, 48, 46, 18};

static GBitmap *s_digits;

// The colon follows the 9, in ASCII as in the picture.
static int prv_glyph_index(char glyph) {
  return glyph - '0';
}

void clock_load(void) {
  s_digits = gbitmap_create_with_resource(RESOURCE_ID_DIGITS);
}

void clock_unload(void) {
  gbitmap_destroy(s_digits);
}

void clock_draw(GContext *ctx, const char *text, GColor color, int top) {
  // Each entry of the palette is a level of opacity.
  GColor *palette = gbitmap_get_palette(s_digits);
  for (int i = 0; i < 4; i++) {
    palette[i] = (GColor){.a = palette[i].a, .r = color.r, .g = color.g, .b = color.b};
  }

  int width = 0;
  for (const char *glyph = text; *glyph; glyph++) {
    width += ADVANCES[prv_glyph_index(*glyph)];
  }

  int x = FACE_CENTER_X - (width + 1) / 2;
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  for (const char *glyph = text; *glyph; glyph++) {
    const int index = prv_glyph_index(*glyph);
    gbitmap_set_bounds(s_digits, GRect(index * CELL_WIDTH, 0, CELL_WIDTH, CELL_HEIGHT));
    graphics_draw_bitmap_in_rect(ctx, s_digits,
                                 GRect(x - ORIGIN_X, top - DIGIT_TOP, CELL_WIDTH, CELL_HEIGHT));
    x += ADVANCES[index];
  }
}
