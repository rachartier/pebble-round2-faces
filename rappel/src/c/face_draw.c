#include "common/face_draw.h"

#include "common/clock.h"
#include "common/face_parts.h"

#define REMINDER_WINDOW (60 * 60)
#define PANEL_TOP 160
#define PANEL_RADIUS 113

#define GAUGE_OUTER_RADIUS 123
#define GAUGE_WIDTH 5
#define GAUGE_DOTS 120

// Goes round the screen from the top: a solid line for the charge, then dots.
static void prv_draw_gauge(GContext *ctx, int battery_percent) {
  const GRect circle = GRect(FACE_CENTER_X - GAUGE_OUTER_RADIUS, FACE_CENTER_X - GAUGE_OUTER_RADIUS,
                             2 * GAUGE_OUTER_RADIUS, 2 * GAUGE_OUTER_RADIUS);
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_radial(ctx, circle, GOvalScaleModeFitCircle, GAUGE_WIDTH, 0,
                       TRIG_MAX_ANGLE * battery_percent / 100);

  const int dot_radius = GAUGE_OUTER_RADIUS - GAUGE_WIDTH / 2 - 1;
  for (int i = GAUGE_DOTS * battery_percent / 100 + 1; i < GAUGE_DOTS; i++) {
    const int32_t angle = TRIG_MAX_ANGLE * i / GAUGE_DOTS;
    graphics_fill_rect(ctx,
                       GRect(FACE_CENTER_X - 1 + sin_lookup(angle) * dot_radius / TRIG_MAX_RATIO,
                             FACE_CENTER_X - 1 - cos_lookup(angle) * dot_radius / TRIG_MAX_RATIO,
                             2, 2),
                       0, GCornerNone);
  }
}

static bool prv_is_imminent(const CalendarEvent *event, time_t now) {
  return event->state == EVENT_SET && !event->all_day && event->start > now &&
         event->start - now <= REMINDER_WINDOW;
}

// Replaces the event and the steps with a coloured panel: the only colour of the face.
static void prv_draw_reminder(GContext *ctx, const CalendarEvent *event, time_t now, GColor color) {
  graphics_context_set_fill_color(ctx, color);
  graphics_fill_circle(ctx, GPoint(FACE_CENTER_X, FACE_CENTER_X), PANEL_RADIUS);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, GRect(0, 0, 260, PANEL_TOP), 0, GCornerNone);

  char text[24];
  const int minutes = (event->start - now + 59) / 60;
  snprintf(text, sizeof(text), "dans %d min", minutes);
  graphics_context_set_text_color(ctx, gcolor_legible_over(color));
  parts_draw_centered(ctx, text, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD), 162, 32, 180);
  parts_draw_centered(ctx, event->title, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD), 193, 28,
                      134);
}

void face_draw(GContext *ctx, const FaceState *state, time_t now) {
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, GRect(0, 0, 260, 260), 0, GCornerNone);

  graphics_context_set_text_color(ctx, GColorBlack);
  if (prv_is_imminent(&state->event, now)) {
    prv_draw_reminder(ctx, &state->event, now, state->theme_color);
  } else {
    parts_draw_event(ctx, &state->event, now, 162);
    parts_draw_steps(ctx, state->steps, 198);
  }
  prv_draw_gauge(ctx, state->battery_percent);

  graphics_context_set_text_color(ctx, GColorBlack);
  if (parts_weather_is_fresh(&state->weather, now)) {
    parts_draw_weather(ctx, &state->weather, now, 45);
  }
  parts_draw_date(ctx, now, 60);

  char text[8];
  parts_format_clock(text, sizeof(text), now);
  clock_draw(ctx, text, GColorBlack, FACE_CENTER_X, 94);
}
