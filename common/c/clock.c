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

static const DigitSheet *prv_sheet_for(const GBitmap *digits) {
  // Each face names its picture in package.json; only the height of the cells tells them apart.
  return gbitmap_get_bounds(digits).size.h == LARGE.cell.h ? &LARGE : &SMALL;
}

void clock_load(void) {
  s_digits = gbitmap_create_with_resource(RESOURCE_ID_DIGITS);
  s_sheet = prv_sheet_for(s_digits);
}

void clock_unload(void) {
  gbitmap_destroy(s_digits);
}

static void prv_draw_with(GContext *ctx, GBitmap *digits, const DigitSheet *sheet,
                          const char *text, GColor color, int center_x, int top) {
  // Each entry of the palette is a level of opacity.
  GColor *palette = gbitmap_get_palette(digits);
  for (int i = 0; i < 4; i++) {
    palette[i] = (GColor){.a = palette[i].a, .r = color.r, .g = color.g, .b = color.b};
  }

  int width = 0;
  for (const char *glyph = text; *glyph; glyph++) {
    width += sheet->advances[prv_glyph_index(*glyph)];
  }

  const GSize cell = sheet->cell;
  int x = center_x - (width + 1) / 2;
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  for (const char *glyph = text; *glyph; glyph++) {
    const int index = prv_glyph_index(*glyph);
    gbitmap_set_bounds(digits, GRect(index * cell.w, 0, cell.w, cell.h));
    graphics_draw_bitmap_in_rect(ctx, digits,
                                 GRect(x - ORIGIN_X, top - DIGIT_TOP, cell.w, cell.h));
    x += sheet->advances[index];
  }
}

void clock_draw(GContext *ctx, const char *text, GColor color, int center_x, int top) {
  prv_draw_with(ctx, s_digits, s_sheet, text, color, center_x, top);
}

void clock_draw_resource(GContext *ctx, uint32_t resource_id, const char *text, GColor color,
                         int center_x, int top) {
  GBitmap *digits = gbitmap_create_with_resource(resource_id);
  prv_draw_with(ctx, digits, prv_sheet_for(digits), text, color, center_x, top);
  gbitmap_destroy(digits);
}
