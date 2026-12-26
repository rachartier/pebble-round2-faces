#include "gauge.h"

#include "face_parts.h"
#include "smooth.h"

// Distances are from the centre of the screen, in 1/SMOOTH_UNIT px.
#define CENTER_Y 130
#define HALF_THICKNESS 28
#define LOW_BATTERY_PERCENT 20

typedef struct {
  int radius;
  int half_width;
  int top_row;  // of the pixels the gauge can touch
  int bottom_row;
} GaugeShape;

static const GaugeShape AT_EDGE = {
  .radius = 122 * SMOOTH_UNIT, .half_width = 24 * SMOOTH_UNIT, .top_row = 246, .bottom_row = 256};
static const GaugeShape INSIDE_RING = {
  .radius = 110 * SMOOTH_UNIT, .half_width = 20 * SMOOTH_UNIT, .top_row = 234, .bottom_row = 244};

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
  const int reach_x = half_width / SMOOTH_UNIT + 4;
  const int left = -half_width;
  const int right = half_width;
  const int tip = left + 2 * half_width * battery_percent / 100;
  const int end_y = smooth_isqrt(radius * radius - left * left);
  const int tip_y = smooth_isqrt(radius * radius - tip * tip);
  const GColor fill_color = battery_percent <= LOW_BATTERY_PERCENT ? GColorRed : ink;

  for (int row = shape->top_row; row <= shape->bottom_row; row++) {
    const int y = (row - CENTER_Y) * SMOOTH_UNIT + SMOOTH_UNIT / 2;
    for (int column = -reach_x; column < reach_x; column++) {
      const int x = column * SMOOTH_UNIT + SMOOTH_UNIT / 2;
      const int to_arc = abs(prv_distance(x, y) - radius);

      // Past an end, the distance to that end rounds it off.
      const int track_dist = x < left    ? prv_distance(x - left, y - end_y)
                             : x > right ? prv_distance(x - right, y - end_y)
                                         : to_arc;
      const int track_cov = prv_coverage(track_dist, HALF_THICKNESS);
      if (track_cov == 0) {
        continue;
      }

      GColor color = smooth_mix(background, GColorLightGray, track_cov);
      if (battery_percent > 0) {
        const int fill_dist = x < left  ? prv_distance(x - left, y - end_y)
                              : x > tip ? prv_distance(x - tip, y - tip_y)
                                        : to_arc;
        const int fill_cov = prv_coverage(fill_dist, HALF_THICKNESS);
        if (fill_cov > 0) {
          color = smooth_mix(color, fill_color, fill_cov);
        }
      }
      graphics_context_set_stroke_color(ctx, color);
      graphics_draw_pixel(ctx, GPoint(FACE_CENTER_X + column, row));
    }
  }
}
