#include "common/face_draw.h"

#include "common/face_parts.h"
#include "common/icons.h"

#define WEATHER_CENTER_Y 43
#define WEATHER_TEXT_GAP 5

#define GAUGE_TOP 164
#define GAUGE_WIDTH 204

static const char *const MONTHS[] = {"JAN",  "FÉV",  "MARS", "AVR", "MAI", "JUIN",
                                     "JUIL", "AOÛT", "SEPT", "OCT", "NOV", "DÉC"};

static void prv_draw_weather(GContext *ctx, const Weather *weather, time_t now) {
  const SunPosition sun = parts_sun_position(weather, now);
  const bool night = sun.known && sun.night;
  const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
  char text[8];
  snprintf(text, sizeof(text), "%d°", weather->temperature);
  const GSize text_size = graphics_text_layout_get_content_size(
    text, font, GRect(0, 0, 100, 32), GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft);

  // The clearance is half the width of the icon, so the pair stays centred whatever the weather.
  const int half_icon = icons_weather_clearance(weather->code, night);
  const int left = FACE_CENTER_X - (2 * half_icon + WEATHER_TEXT_GAP + text_size.w) / 2;
  icons_draw_weather(ctx, GPoint(left + half_icon, WEATHER_CENTER_Y), weather->code, night,
                     GColorBlack);
  graphics_draw_text(
    ctx, text, font,
    GRect(left + 2 * half_icon + WEATHER_TEXT_GAP, WEATHER_CENTER_Y - 17, text_size.w, 32),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

// A solid line for the charge, then dots.
static void prv_draw_gauge(GContext *ctx, int battery_percent) {
  const int left = FACE_CENTER_X - GAUGE_WIDTH / 2;
  const int charge_width = GAUGE_WIDTH * battery_percent / 100;
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, GRect(left, GAUGE_TOP, charge_width, 3), 0, GCornerNone);
  for (int x = charge_width + 2; x < GAUGE_WIDTH; x += 4) {
    graphics_fill_rect(ctx, GRect(left + x, GAUGE_TOP + 1, 2, 1), 0, GCornerNone);
  }
}

void face_draw(GContext *ctx, const FaceState *state, GFont clock_font, time_t now) {
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, GRect(0, 0, 260, 260), 0, GCornerNone);

  graphics_context_set_text_color(ctx, GColorBlack);
  if (parts_weather_is_fresh(&state->weather, now)) {
    prv_draw_weather(ctx, &state->weather, now);
  }

  char text[24];
  const struct tm *today = localtime(&now);
  snprintf(text, sizeof(text), "%s %d %s", PARTS_WEEKDAYS[today->tm_wday], today->tm_mday,
           MONTHS[today->tm_mon]);
  parts_draw_centered(ctx, text, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD), 60, 32, 200);

  graphics_context_set_text_color(ctx, state->theme_color);
  parts_format_clock(text, sizeof(text), now);
  parts_draw_centered(ctx, text, clock_font, 63, 110, 250);

  graphics_context_set_text_color(ctx, GColorBlack);
  prv_draw_gauge(ctx, state->battery_percent);
  parts_draw_event(ctx, &state->event, now, 170);
  parts_draw_steps(ctx, state->steps, 206);
}
