#include "common/face_draw.h"

#include "common/clock.h"
#include "common/face_parts.h"
#include "common/icons.h"

#define CLOCK_CENTER_X 76

#define GAUGE_X 136
#define GAUGE_TOP 45
#define GAUGE_HEIGHT 170

#define DAY_X 147
#define DAY_WIDTH 92

static void prv_draw_day_text(GContext *ctx, const char *text, const char *font_key, int top,
                              int height) {
  graphics_draw_text(ctx, text, fonts_get_system_font(font_key),
                     GRect(DAY_X, top, DAY_WIDTH, height), GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentLeft, NULL);
}

// Separates the two columns: a solid line for the charge, from the bottom, then dots.
static void prv_draw_gauge(GContext *ctx, int battery_percent) {
  const int bottom = GAUGE_TOP + GAUGE_HEIGHT;
  const int charge_height = GAUGE_HEIGHT * battery_percent / 100;
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, GRect(GAUGE_X, bottom - charge_height, 3, charge_height), 0, GCornerNone);
  for (int y = charge_height + 4; y <= GAUGE_HEIGHT; y += 4) {
    graphics_fill_rect(ctx, GRect(GAUGE_X + 1, bottom - y, 1, 2), 0, GCornerNone);
  }
}

static void prv_draw_weather(GContext *ctx, const Weather *weather, time_t now) {
  const SunPosition sun = parts_sun_position(weather, now);
  const bool night = sun.known && sun.night;
  const int half_icon = icons_weather_clearance(weather->code, night);
  icons_draw_weather(ctx, GPoint(DAY_X + half_icon - 4, 93), weather->code, night, GColorBlack);

  char text[8];
  snprintf(text, sizeof(text), "%d°", weather->temperature);
  graphics_draw_text(ctx, text, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),
                     GRect(DAY_X + 2 * half_icon, 76, 46, 32), GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentLeft, NULL);
}

static void prv_draw_event(GContext *ctx, const CalendarEvent *event, time_t now) {
  if (event->state == EVENT_UNAVAILABLE) {
    prv_draw_day_text(ctx, "Agenda indisponible", FONT_KEY_GOTHIC_18_BOLD, 118, 40);
  } else if (event->state == EVENT_NONE || now >= event->end) {
    prv_draw_day_text(ctx, "Rien de prévu", FONT_KEY_GOTHIC_24_BOLD, 118, 56);
  } else if (event->all_day) {
    prv_draw_day_text(ctx, event->title, FONT_KEY_GOTHIC_24_BOLD, 118, 56);
  } else {
    char start[8];
    parts_format_clock(start, sizeof(start), event->start);
    prv_draw_day_text(ctx, start, FONT_KEY_GOTHIC_28_BOLD, 112, 32);
    prv_draw_day_text(ctx, event->title, FONT_KEY_GOTHIC_18_BOLD, 141, 40);
  }
}

void face_draw(GContext *ctx, const FaceState *state, time_t now) {
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, GRect(0, 0, 260, 260), 0, GCornerNone);
  prv_draw_gauge(ctx, state->battery_percent);

  char text[24];
  parts_format_clock(text, sizeof(text), now);
  text[2] = '\0';  // splits "13:17" into the hours and the minutes
  clock_draw(ctx, text, state->theme_color, CLOCK_CENTER_X, 59);
  clock_draw(ctx, text + 3, state->theme_color, CLOCK_CENTER_X, 136);

  graphics_context_set_text_color(ctx, GColorBlack);
  const struct tm *today = localtime(&now);
  snprintf(text, sizeof(text), "%s %d", PARTS_WEEKDAYS[today->tm_wday], today->tm_mday);
  prv_draw_day_text(ctx, text, FONT_KEY_GOTHIC_24_BOLD, 42, 32);
  if (parts_weather_is_fresh(&state->weather, now)) {
    prv_draw_weather(ctx, &state->weather, now);
  }
  prv_draw_event(ctx, &state->event, now);
  parts_format_steps(text, sizeof(text), state->steps);
  prv_draw_day_text(ctx, text, FONT_KEY_GOTHIC_18, 188, 24);
}
