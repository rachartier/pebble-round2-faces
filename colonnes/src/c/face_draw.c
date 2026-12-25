#include "common/face_draw.h"

#include "common/clock.h"
#include "common/face_parts.h"

#define CLOCK_CENTER_X 76

#define GAUGE_X 136

#define DAY_X 147
#define DAY_WIDTH 92

static void prv_draw_day_text(GContext *ctx, const char *text, const char *font_key, int top,
                              int height) {
  graphics_draw_text(ctx, text, fonts_get_system_font(font_key),
                     GRect(DAY_X, top, DAY_WIDTH, height), GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentLeft, NULL);
}

// Separates two columns: a solid line for the charge, from the bottom, then dots.
static void prv_draw_gauge(GContext *ctx, int battery_percent, int x, int top, int height) {
  const int bottom = top + height;
  const int charge_height = height * battery_percent / 100;
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, GRect(x, bottom - charge_height, 3, charge_height), 0, GCornerNone);
  for (int y = charge_height + 4; y <= height; y += 4) {
    graphics_fill_rect(ctx, GRect(x + 1, bottom - y, 1, 2), 0, GCornerNone);
  }
}

static void prv_draw_event(GContext *ctx, const CalendarEvent *event, time_t now) {
  if (event->state == EVENT_UNAVAILABLE) {
    prv_draw_day_text(ctx, "Agenda indisponible", FONT_KEY_GOTHIC_18_BOLD, 118, 40);
  } else if (event->state == EVENT_NONE || now >= event->end) {
    prv_draw_day_text(ctx, "Rien de prévu", FONT_KEY_GOTHIC_24_BOLD, 118, 56);
  } else if (event->all_day) {
    prv_draw_day_text(ctx, event->title, FONT_KEY_GOTHIC_24_BOLD, 118, 56);
  } else {
    const bool running = parts_event_is_running(event, now);
    char clock[8];
    char text[12];
    parts_format_clock(clock, sizeof(clock), running ? event->end : event->start);
    snprintf(text, sizeof(text), "%s%s", running ? "fin " : "", clock);
    prv_draw_day_text(ctx, text, FONT_KEY_GOTHIC_28_BOLD, 112, 32);
    prv_draw_day_text(ctx, event->title, FONT_KEY_GOTHIC_18_BOLD, 141, 40);
  }
}

// The hours above the minutes, and the day beside them.
static void prv_draw_columns(GContext *ctx, const FaceState *state, time_t now, const char *hours,
                             const char *minutes) {
  prv_draw_gauge(ctx, state->battery_percent, GAUGE_X, 45, 170);
  clock_draw(ctx, hours, state->theme_color, CLOCK_CENTER_X, 59);
  clock_draw(ctx, minutes, state->theme_color, CLOCK_CENTER_X, 136);

  char text[24];
  graphics_context_set_text_color(ctx, GColorBlack);
  const struct tm *today = localtime(&now);
  snprintf(text, sizeof(text), "%s %d", PARTS_WEEKDAYS[today->tm_wday], today->tm_mday);
  prv_draw_day_text(ctx, text, FONT_KEY_GOTHIC_24_BOLD, 42, 32);
  if (parts_weather_is_fresh(&state->weather, now)) {
    parts_draw_weather(ctx, &state->weather, now, GTextAlignmentLeft,
                       state->weather.code == WEATHER_UNKNOWN ? DAY_X : DAY_X - 4, 93);
  }
  prv_draw_event(ctx, &state->event, now);
  parts_format_status(text, sizeof(text), state);
  prv_draw_day_text(ctx, text,
                    state->phone_connected ? FONT_KEY_GOTHIC_18 : FONT_KEY_GOTHIC_18_BOLD, 188, 24);
}

// Everything above the preview of the next event, which would hide the minutes otherwise.
static void prv_draw_compact(GContext *ctx, const FaceState *state, time_t now, const char *hours,
                             const char *minutes) {
  if (parts_weather_is_fresh(&state->weather, now)) {
    parts_draw_weather(ctx, &state->weather, now, GTextAlignmentCenter, FACE_CENTER_X, 34);
  }
  parts_draw_date(ctx, now, 51);
  prv_draw_gauge(ctx, state->battery_percent, FACE_CENTER_X - 1, 87, 65);
  clock_draw(ctx, hours, state->theme_color, 71, 87);
  clock_draw(ctx, minutes, state->theme_color, 190, 87);
}

void face_draw(GContext *ctx, const FaceState *state, time_t now) {
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, GRect(0, 0, 260, 260), 0, GCornerNone);
  graphics_context_set_text_color(ctx, GColorBlack);

  char clock[8];
  parts_format_clock(clock, sizeof(clock), now);
  clock[2] = '\0';  // splits "13:17" into the hours and the minutes
  if (state->bottom_covered) {
    prv_draw_compact(ctx, state, now, clock, clock + 3);
  } else {
    prv_draw_columns(ctx, state, now, clock, clock + 3);
  }
}
