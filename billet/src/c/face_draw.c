#include "common/face_draw.h"

#include "common/clock.h"
#include "common/face_parts.h"

#define WEATHER_CENTER_Y 40

#define GAUGE_TOP 164
#define GAUGE_TOP_WHEN_COVERED 156
#define GAUGE_WIDTH 204

#define REMINDER_WINDOW (60 * 60)
#define REMINDER_TOP 171

// A solid line for the charge, then dots.
static void prv_draw_gauge(GContext *ctx, int battery_percent, int top) {
  const int left = FACE_CENTER_X - GAUGE_WIDTH / 2;
  const int charge_width = GAUGE_WIDTH * battery_percent / 100;
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, GRect(left, top, charge_width, 3), 0, GCornerNone);
  for (int x = charge_width + 2; x < GAUGE_WIDTH; x += 4) {
    graphics_fill_rect(ctx, GRect(left + x, top + 1, 2, 1), 0, GCornerNone);
  }
}

static bool prv_is_imminent(const CalendarEvent *event, time_t now) {
  return event->state == EVENT_SET && !event->all_day && event->start > now &&
         event->start - now <= REMINDER_WINDOW;
}

// Fills the bottom of the screen, in place of the event and the steps.
static void prv_draw_reminder(GContext *ctx, const CalendarEvent *event, time_t now, GColor color) {
  graphics_context_set_fill_color(ctx, color);
  graphics_fill_rect(ctx, GRect(0, REMINDER_TOP, 260, 260 - REMINDER_TOP), 0, GCornerNone);

  char text[24];
  const int minutes = (event->start - now + 59) / 60;
  snprintf(text, sizeof(text), "dans %d min", minutes);
  graphics_context_set_text_color(ctx, gcolor_legible_over(color));
  parts_draw_centered(ctx, text, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD), 172, 32, 180);
  parts_draw_centered(ctx, event->title, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD), 201, 28,
                      140);
}

void face_draw(GContext *ctx, const FaceState *state, time_t now) {
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, GRect(0, 0, 260, 260), 0, GCornerNone);

  graphics_context_set_text_color(ctx, GColorBlack);
  if (parts_weather_is_fresh(&state->weather, now)) {
    parts_draw_weather(ctx, &state->weather, now, GTextAlignmentCenter, FACE_CENTER_X,
                       WEATHER_CENTER_Y);
  }

  parts_draw_date(ctx, now, 60);

  char text[8];
  parts_format_clock(text, sizeof(text), now);
  clock_draw(ctx, text, state->theme_color, FACE_CENTER_X, 94);

  graphics_context_set_text_color(ctx, GColorBlack);
  prv_draw_gauge(ctx, state->battery_percent,
                 state->bottom_covered ? GAUGE_TOP_WHEN_COVERED : GAUGE_TOP);
  if (state->bottom_covered) {
    // Pebble already shows the event there.
  } else if (prv_is_imminent(&state->event, now)) {
    prv_draw_reminder(ctx, &state->event, now, state->theme_color);
  } else {
    parts_draw_event(ctx, &state->event, now, 170);
    parts_draw_status(ctx, state, 206);
  }
}
