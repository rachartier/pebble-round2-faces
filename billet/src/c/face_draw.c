#include "common/face_draw.h"

#include "common/clock.h"
#include "common/day_ring.h"
#include "common/face_parts.h"
#include "common/gauge.h"

#define WEATHER_CENTER_Y 40

#define SEPARATOR_Y 164
#define SEPARATOR_LENGTH 190

// Makes room for the separator above the preview of Pebble.
#define SEPARATOR_Y_WHEN_COVERED 156
#define LIFT_WHEN_COVERED 6

void face_draw(GContext *ctx, const FaceState *state, time_t now) {
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, GRect(0, 0, 260, 260), 0, GCornerNone);

  const int lift = state->bottom_covered ? LIFT_WHEN_COVERED : 0;
  graphics_context_set_text_color(ctx, GColorBlack);
  if (parts_weather_is_fresh(&state->weather, now)) {
    parts_draw_weather(ctx, &state->weather, now, GTextAlignmentCenter, FACE_CENTER_X,
                       WEATHER_CENTER_Y - lift);
  }

  parts_draw_date(ctx, now, 60 - lift);

  char text[8];
  parts_format_clock(text, sizeof(text), now);
  clock_draw(ctx, text, state->theme_color, FACE_CENTER_X, 94 - lift);

  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, GRect(FACE_CENTER_X - SEPARATOR_LENGTH / 2,
                                state->bottom_covered ? SEPARATOR_Y_WHEN_COVERED : SEPARATOR_Y,
                                SEPARATOR_LENGTH, 2), 0, GCornerNone);

  if (state->day_ring) {
    day_ring_draw(ctx, state, now);
  }
  if (!state->bottom_covered) {
    graphics_context_set_text_color(ctx, GColorBlack);
    parts_draw_event(ctx, &state->event, now, 170);
    parts_draw_status(ctx, state, state->day_ring ? 200 : 206);
  }
  gauge_draw(ctx, state->battery_percent, state->day_ring, GColorBlack, GColorWhite);
}
