#include "day_ring.h"

#include "face_parts.h"

// Mirrors SCHEDULE_HOURS in js/readings.js. An hour short of the full turn, so that the last
// events stay apart from now.
#define WINDOW_SECONDS (11 * SECONDS_PER_HOUR)
#define TURN_MINUTES (12 * MINUTES_PER_HOUR)

#define HALF_DEGREE (TRIG_MAX_ANGLE / 720)
#define BLOCK_GAP (3 * HALF_DEGREE)

// Distances are from the edge of the screen, in pixels.
#define SCREEN_SIZE 260
#define BLOCK_INSET 1
#define BLOCK_THICKNESS 9
#define RAIL_INSET 5
#define HOUR_INSET 11
#define HOUR_LENGTH 3
#define QUARTER_LENGTH 6
#define NOW_LENGTH 14

static int32_t prv_angle(time_t time) {
  const struct tm *local = localtime(&time);
  const int minutes = local->tm_hour % 12 * MINUTES_PER_HOUR + local->tm_min;
  return TRIG_MAX_ANGLE * minutes / TURN_MINUTES;
}

static void prv_draw_arc(GContext *ctx, int inset, int thickness, int32_t from, int32_t to,
                         GColor color) {
  const int size = SCREEN_SIZE - 2 * inset;
  graphics_context_set_fill_color(ctx, color);
  graphics_fill_radial(ctx, GRect(inset, inset, size, size), GOvalScaleModeFitCircle, thickness,
                       from, to);
}

static void prv_draw_block(GContext *ctx, const TimeSlot *slot, time_t now,
                           GColor theme_color) {
  const time_t window_end = now + WINDOW_SECONDS;
  const time_t start = slot->start > now ? slot->start : now;
  const time_t end = slot->end < window_end ? slot->end : window_end;
  if (start >= end) {
    return;
  }
  const int32_t from = prv_angle(start);
  // The gap separates events that follow each other. A short event keeps a visible sliver.
  const int32_t length = TRIG_MAX_ANGLE * ((end - start) / SECONDS_PER_MINUTE) / TURN_MINUTES - BLOCK_GAP;
  prv_draw_arc(ctx, BLOCK_INSET, BLOCK_THICKNESS, from,
               from + (length > 2 * HALF_DEGREE ? length : 2 * HALF_DEGREE),
               parts_slot_color(slot, theme_color));
}

void day_ring_draw(GContext *ctx, const FaceState *state, time_t now) {
  prv_draw_arc(ctx, RAIL_INSET, 1, 0, TRIG_MAX_ANGLE, GColorLightGray);
  for (int hour = 0; hour < 12; hour++) {
    const int32_t angle = TRIG_MAX_ANGLE * hour / 12;
    prv_draw_arc(ctx, HOUR_INSET, hour % 3 == 0 ? QUARTER_LENGTH : HOUR_LENGTH,
                 angle - HALF_DEGREE, angle + HALF_DEGREE, GColorBlack);
  }

  const TimeSlot *shown = NULL;
  for (int i = 0; i < state->schedule.count; i++) {
    const TimeSlot *slot = &state->schedule.slots[i];
    if (slot->is_shown) {
      shown = slot;
    } else {
      prv_draw_block(ctx, slot, now, state->theme_color);
    }
  }
  if (shown) {
    // Last, to stay in sight when events overlap.
    prv_draw_block(ctx, shown, now, state->theme_color);
  }

  const int32_t angle = prv_angle(now);
  prv_draw_arc(ctx, 0, NOW_LENGTH + 1, angle - 5 * HALF_DEGREE, angle + 5 * HALF_DEGREE,
               GColorWhite);
  prv_draw_arc(ctx, 0, NOW_LENGTH, angle - 5 * HALF_DEGREE / 2, angle + 5 * HALF_DEGREE / 2,
               GColorBlack);
}
