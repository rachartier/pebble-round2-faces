#include "horizon.h"

#include "common/smooth.h"

#define SCREEN_HEIGHT 260
#define CENTER_X 130

// The horizon is the bottom of a large circle centred above the screen.
#define CURVE_RADIUS 329
#define CURVE_CENTER_Y -164

// Vertical distances are in 1/SMOOTH_UNIT px.
#define LINE_HALF_HEIGHT 20
#define BLOCK_HEIGHT (7 * SMOOTH_UNIT)

// More pixel rows than the line takes above the curve.
#define LINE_REACH 3

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static int prv_curve_y(int x) {
  const int dx = x - CENTER_X;
  return (int)smooth_isqrt((CURVE_RADIUS * CURVE_RADIUS - dx * dx) * SMOOTH_UNIT * SMOOTH_UNIT) +
         CURVE_CENTER_Y * SMOOTH_UNIT;
}

int horizon_y(int x) {
  return prv_curve_y(x) / SMOOTH_UNIT;
}

// How much of the pixel row starting at `top` is above a height, from 0 to SMOOTH_UNIT.
static int prv_share_above(int top, int height) {
  return MAX(0, MIN(SMOOTH_UNIT, height - top));
}

static bool prv_dither_on(int x, int row, uint8_t d) {
  if (d >= SMOOTH_UNIT) {
    return true;
  }
  const int diag = (x + row) & 3;
  if (d >= 11) {
    return diag != 0;
  }
  if (d >= 6) {
    return (diag & 1) == 0;
  }
  return diag == 0;
}

void horizon_draw(GContext *ctx, GColor sky, const GColor hanging[HORIZON_WIDTH],
                  const uint8_t density[HORIZON_WIDTH]) {
  // The curve is highest at the edges of the screen: above that, the sky is a plain rectangle.
  const int flat_sky_height = horizon_y(0) - LINE_REACH;
  graphics_context_set_fill_color(ctx, sky);
  graphics_fill_rect(ctx, GRect(0, 0, HORIZON_WIDTH, flat_sky_height), 0, GCornerNone);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, GRect(0, flat_sky_height, HORIZON_WIDTH, SCREEN_HEIGHT - flat_sky_height),
                     0, GCornerNone);

  graphics_context_set_fill_color(ctx, sky);
  for (int x = 0; x < HORIZON_WIDTH; x++) {
    const bool has_block = !gcolor_equal(hanging[x], GColorClear) && density[x] > 0;
    const int line_top = prv_curve_y(x) - LINE_HALF_HEIGHT;
    const int line_bottom = line_top + 2 * LINE_HALF_HEIGHT;
    const int block_bottom = line_bottom + (has_block ? BLOCK_HEIGHT : 0);
    const int first_row = line_top / SMOOTH_UNIT;
    graphics_fill_rect(ctx, GRect(x, flat_sky_height, 1, first_row - flat_sky_height), 0,
                       GCornerNone);

    // Each layer hides the one below it down to its own bottom edge.
    for (int row = first_row; row * SMOOTH_UNIT < block_bottom; row++) {
      const int top = row * SMOOTH_UNIT;
      GColor color = GColorWhite;
      if (has_block && prv_dither_on(x, row, density[x])) {
        color = smooth_mix(color, hanging[x], prv_share_above(top, block_bottom));
      }
      color = smooth_mix(color, GColorBlack, prv_share_above(top, line_bottom));
      color = smooth_mix(color, sky, prv_share_above(top, line_top));
      graphics_context_set_stroke_color(ctx, color);
      graphics_draw_pixel(ctx, GPoint(x, row));
    }
  }
}
