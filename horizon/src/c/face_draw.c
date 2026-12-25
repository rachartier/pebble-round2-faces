#include "common/face_draw.h"

#include "common/clock.h"
#include "common/face_parts.h"
#include "common/gauge.h"
#include "common/icons.h"
#include "common/timeline.h"
#include "horizon.h"

#define NIGHT_SKY GColorOxfordBlue

// The path of the sun, or of the moon at night.
#define ARC_CENTER GPoint(FACE_CENTER_X, 134)
#define ARC_RADIUS 109
#define ARC_HALF_ANGLE (TRIG_MAX_ANGLE * 124 / 1000)
#define ARC_LENGTH 170
#define ARC_DASH 8
#define ARC_END_RADIUS 6

// The part of the horizon that shows the events.
#define LINE_LEFT 14
#define LINE_LENGTH (HORIZON_WIDTH - 2 * LINE_LEFT)

static int prv_round_ratio(int value) {
  return (value + (value >= 0 ? TRIG_MAX_RATIO / 2 : -TRIG_MAX_RATIO / 2)) / TRIG_MAX_RATIO;
}

// `position` goes from 0 to ARC_LENGTH, left to right.
static GPoint prv_arc_point(int position) {
  const int angle = -ARC_HALF_ANGLE + 2 * ARC_HALF_ANGLE * position / ARC_LENGTH;
  return GPoint(ARC_CENTER.x + prv_round_ratio(sin_lookup(angle) * ARC_RADIUS),
                ARC_CENTER.y - prv_round_ratio(cos_lookup(angle) * ARC_RADIUS));
}

static void prv_draw_arc_end(GContext *ctx, GPoint point) {
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_circle(ctx, point, ARC_END_RADIUS);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_circle(ctx, point, ARC_END_RADIUS - 2);
}

static void prv_draw_sun_arc(GContext *ctx, SunPosition sun, WeatherCode code, GColor ink) {
  const int marker = ARC_LENGTH * sun.elapsed / sun.length;
  const int clearance = icons_weather_clearance(code, sun.night);

  // Dashes start from the marker, so that it never cuts one into crumbs.
  graphics_context_set_fill_color(ctx, ink);
  for (int i = 0; i <= ARC_LENGTH; i++) {
    const int distance = abs(i - marker) - clearance;
    if (distance >= 0 && (distance / ARC_DASH) % 2 == 0) {
      const GPoint point = prv_arc_point(i);
      graphics_fill_rect(ctx, GRect(point.x, point.y, 2, 2), 0, GCornerNone);
    }
  }

  if (marker >= clearance + ARC_END_RADIUS) {
    prv_draw_arc_end(ctx, prv_arc_point(0));
  }
  if (ARC_LENGTH - marker >= clearance + ARC_END_RADIUS) {
    prv_draw_arc_end(ctx, prv_arc_point(ARC_LENGTH));
  }

  icons_draw_weather(ctx, prv_arc_point(marker), code, sun.night, ink);
}

// Under the horizon, between the blocks.
static void prv_draw_ticks(GContext *ctx, time_t now, const TimelineBlock *blocks, int count) {
  int ticks[TIMELINE_TICKS];
  timeline_find_ticks(now, LINE_LENGTH, ticks);
  graphics_context_set_fill_color(ctx, GColorBlack);
  for (int i = 0; i < TIMELINE_TICKS; i++) {
    if (!timeline_tick_is_free(blocks, count, ticks[i])) {
      continue;
    }
    const int x = LINE_LEFT + ticks[i];
    graphics_fill_rect(ctx, GRect(x, horizon_y(x) + 1, TIMELINE_TICK_WIDTH, TIMELINE_TICK_LENGTH),
                       0, GCornerNone);
  }
}

static void prv_draw_landscape(GContext *ctx, const FaceState *state, time_t now, GColor sky,
                               GColor ink) {
  GColor hanging[HORIZON_WIDTH];
  for (int x = 0; x < HORIZON_WIDTH; x++) {
    hanging[x] = GColorClear;
  }
  TimelineBlock blocks[SCHEDULE_MAX_SLOTS];
  const int count = timeline_find_blocks(state, now, LINE_LENGTH, blocks);
  for (int i = 0; i < count; i++) {
    for (int x = blocks[i].from; x < blocks[i].to; x++) {
      hanging[LINE_LEFT + x] = timeline_block_color(&blocks[i], state->theme_color);
    }
  }
  horizon_draw(ctx, sky, hanging);

  if (count > 0) {
    prv_draw_ticks(ctx, now, blocks, count);
    const int x = LINE_LEFT + timeline_now(LINE_LENGTH);
    timeline_draw_marker(ctx, GPoint(x, horizon_y(x) - 2), ink);
  }
}

void face_draw(GContext *ctx, const FaceState *state, time_t now) {
  const SunPosition sun = parts_sun_position(&state->weather, now);
  const bool dark_sky = state->night_sky && sun.known && sun.night;
  const GColor sky = dark_sky ? NIGHT_SKY : state->theme_color;
  const GColor ink = gcolor_legible_over(sky);
  const bool weather_is_fresh = parts_weather_is_fresh(&state->weather, now);

  prv_draw_landscape(ctx, state, now, sky, ink);
  if (sun.known) {
    prv_draw_sun_arc(ctx, sun, weather_is_fresh ? state->weather.code : WEATHER_UNKNOWN, ink);
  }

  char text[24];
  graphics_context_set_text_color(ctx, ink);
  parts_format_clock(text, sizeof(text), now);
  clock_draw(ctx, text, ink, FACE_CENTER_X, 82);

  const struct tm *today = localtime(&now);
  if (weather_is_fresh) {
    snprintf(text, sizeof(text), "%s %d · %d°", PARTS_WEEKDAYS[today->tm_wday], today->tm_mday,
             state->weather.temperature);
  } else {
    snprintf(text, sizeof(text), "%s %d", PARTS_WEEKDAYS[today->tm_wday], today->tm_mday);
  }
  parts_draw_centered(ctx, text, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD), 55, 24, 150);

  graphics_context_set_text_color(ctx, GColorBlack);
  if (!state->bottom_covered) {
    parts_draw_event(ctx, &state->event, now, 177);
    parts_draw_status(ctx, state, 208);
  }
  gauge_draw(ctx, state->battery_percent, false, GColorBlack, GColorWhite);
}
