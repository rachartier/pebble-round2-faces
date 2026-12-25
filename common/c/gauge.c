#include "gauge.h"

#include "face_parts.h"
#include "smooth.h"

// Distances are from the centre of the screen, in 1/SMOOTH_UNIT px.
#define CENTER_Y 130
#define CHARGE_HALF_THICKNESS 26
#define RAIL_HALF_THICKNESS 8

typedef struct {
  int radius;
  int half_width;
  int top_row;  // of the pixels the gauge can touch
  int bottom_row;
} GaugeShape;

static const GaugeShape AT_EDGE = {
  .radius = 122 * SMOOTH_UNIT, .half_width = 42 * SMOOTH_UNIT, .top_row = 240, .bottom_row = 255};
static const GaugeShape INSIDE_RING = {
  .radius = 110 * SMOOTH_UNIT, .half_width = 30 * SMOOTH_UNIT, .top_row = 228, .bottom_row = 243};

static int prv_distance(int dx, int dy) {
  return smooth_isqrt(dx * dx + dy * dy);
}

static int prv_coverage(int distance, int half_thickness) {
  const int coverage = half_thickness - distance + SMOOTH_UNIT / 2;
  return coverage < 0 ? 0 : coverage > SMOOTH_UNIT ? SMOOTH_UNIT : coverage;
}

void gauge_draw(GContext *ctx, int battery_percent, bool inside_ring, GColor ink,
                GColor background) {
  const GaugeShape *shape = inside_ring ? &INSIDE_RING : &AT_EDGE;
  const int radius = shape->radius;
  const int half_width = shape->half_width;
  const int reach_x = half_width / SMOOTH_UNIT + 3;
  const int left = -half_width;
  const int tip = left + 2 * half_width * battery_percent / 100;
  const int left_y = smooth_isqrt(radius * radius - left * left);
  const int tip_y = smooth_isqrt(radius * radius - tip * tip);

  for (int row = shape->top_row; row <= shape->bottom_row; row++) {
    const int y = (row - CENTER_Y) * SMOOTH_UNIT + SMOOTH_UNIT / 2;
    for (int column = -reach_x; column < reach_x; column++) {
      const int x = column * SMOOTH_UNIT + SMOOTH_UNIT / 2;
      const int to_arc = abs(prv_distance(x, y) - radius);

      int coverage = 0;
      if (battery_percent > 0) {
        // Past an end, the distance to that end rounds it off.
        const int distance = x < left  ? prv_distance(x - left, y - left_y)
                             : x > tip ? prv_distance(x - tip, y - tip_y)
                                       : to_arc;
        coverage = prv_coverage(distance, CHARGE_HALF_THICKNESS);
      }
      if (x > tip && x <= half_width) {
        // Lighter than the charge, even where it covers a whole pixel.
        const int rail = prv_coverage(to_arc, RAIL_HALF_THICKNESS) * 3 / 4;
        coverage = coverage > rail ? coverage : rail;
      }
      if (coverage > 0) {
        graphics_context_set_stroke_color(ctx, smooth_mix(background, ink, coverage));
        graphics_draw_pixel(ctx, GPoint(FACE_CENTER_X + column, row));
      }
    }
  }
}
