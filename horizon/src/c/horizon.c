#include "horizon.h"

#define SCREEN_SIZE 260
#define CENTER_X 130

// The horizon is the bottom of a large circle centred above the screen.
#define CURVE_RADIUS 329
#define CURVE_CENTER_Y -164

// Vertical distances are in 1/16 px, to smooth the edges of the gauge.
#define UNIT 16
#define RAIL_HALF_HEIGHT 24
#define CHARGE_HALF_HEIGHT 42

// Pixel rows the gauge can touch on each side of the curve.
#define GAUGE_REACH 3

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static uint32_t prv_isqrt(uint32_t value) {
  uint32_t root = 0;
  for (uint32_t bit = 1u << 30; bit != 0; bit >>= 2) {
    if (value >= root + bit) {
      value -= root + bit;
      root = (root >> 1) + bit;
    } else {
      root >>= 1;
    }
  }
  return root;
}

static int prv_curve_y(int x) {
  const int dx = x - CENTER_X;
  return (int)prv_isqrt((CURVE_RADIUS * CURVE_RADIUS - dx * dx) * UNIT * UNIT) +
         CURVE_CENTER_Y * UNIT;
}

// How much of the pixel row starting at `top` the band around `middle` covers, from 0 to UNIT.
static int prv_coverage(int top, int middle, int half_height) {
  const int from = MAX(top, middle - half_height);
  const int to = MIN(top + UNIT, middle + half_height);
  return MAX(0, to - from);
}

static int prv_mix_channel(int under, int over, int coverage) {
  return (under * (UNIT - coverage) + over * coverage + UNIT / 2) / UNIT;
}

static GColor prv_mix(GColor under, GColor over, int coverage) {
  return (GColor){
    .a = 3,
    .r = prv_mix_channel(under.r, over.r, coverage),
    .g = prv_mix_channel(under.g, over.g, coverage),
    .b = prv_mix_channel(under.b, over.b, coverage),
  };
}

static int prv_charge_half_height(int x, int battery_percent) {
  if (battery_percent <= 0) {
    return 0;
  }
  if (battery_percent >= 100) {
    return CHARGE_HALF_HEIGHT;
  }
  const int tip = SCREEN_SIZE * UNIT * battery_percent / 100;
  const int into_cap = x * UNIT + UNIT / 2 - (tip - CHARGE_HALF_HEIGHT);
  if (into_cap <= 0) {
    return CHARGE_HALF_HEIGHT;
  }
  if (into_cap >= CHARGE_HALF_HEIGHT) {
    return 0;
  }
  return (int)prv_isqrt(CHARGE_HALF_HEIGHT * CHARGE_HALF_HEIGHT - into_cap * into_cap);
}

void horizon_draw(GContext *ctx, GColor sky, int battery_percent) {
  // The curve is highest at the edges of the screen: above that, the sky is a plain rectangle.
  const int flat_sky_height = prv_curve_y(0) / UNIT - GAUGE_REACH;
  graphics_context_set_fill_color(ctx, sky);
  graphics_fill_rect(ctx, GRect(0, 0, SCREEN_SIZE, flat_sky_height), 0, GCornerNone);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, GRect(0, flat_sky_height, SCREEN_SIZE, SCREEN_SIZE - flat_sky_height), 0,
                     GCornerNone);

  graphics_context_set_fill_color(ctx, sky);
  for (int x = 0; x < SCREEN_SIZE; x++) {
    const int middle = prv_curve_y(x);
    const int middle_row = middle / UNIT;
    graphics_fill_rect(ctx, GRect(x, flat_sky_height, 1, middle_row - flat_sky_height), 0,
                       GCornerNone);

    const int charge_half_height = prv_charge_half_height(x, battery_percent);
    for (int row = middle_row - GAUGE_REACH; row <= middle_row + GAUGE_REACH; row++) {
      const int top = row * UNIT;
      const bool above = top + UNIT / 2 < middle;
      int rail = prv_coverage(top, middle, RAIL_HALF_HEIGHT);
      if (above) {
        // Grey mixed with the sky gives stray hues in 64 colours, so this edge stays sharp.
        rail = rail >= UNIT / 2 ? UNIT : 0;
      }
      const int charge = prv_coverage(top, middle, charge_half_height);
      if (rail == 0 && charge == 0) {
        continue;
      }
      const GColor under = prv_mix(above ? sky : GColorWhite, GColorDarkGray, rail);
      graphics_context_set_stroke_color(ctx, prv_mix(under, GColorBlack, charge));
      graphics_draw_pixel(ctx, GPoint(x, row));
    }
  }
}
