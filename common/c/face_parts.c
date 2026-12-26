#include "face_parts.h"

#include "icons.h"

#define WEATHER_MAX_AGE (3 * 60 * 60)
#define TEXT_MAX_WIDTH 190
// Keeps the second line, lower in the circle, clear of the day ring.
#define TWO_LINES_WIDTH 176
#define STATUS_MAX_WIDTH 136
#define WEATHER_TEXT_GAP 5
// Out of 24. Far from the vivid colours, yet visible on white.
#define PALE_LIGHTNESS 13

const char *const PARTS_WEEKDAYS[7] = {"DIM", "LUN", "MAR", "MER", "JEU", "VEN", "SAM"};

static const char *const MONTHS[] = {"JAN",  "FÉV",  "MARS", "AVR", "MAI", "JUIN",
                                     "JUIL", "AOÛT", "SEPT", "OCT", "NOV", "DÉC"};

bool parts_weather_is_fresh(const Weather *weather, time_t now) {
  return weather->received_at != 0 && now - weather->received_at < WEATHER_MAX_AGE;
}

// Works from sun times of any past day: they barely move from one day to the next.
SunPosition parts_sun_position(const Weather *weather, time_t now) {
  const int day_length = weather->sunset - weather->sunrise;
  if (weather->sunrise == 0 || day_length <= 0 || day_length >= SECONDS_PER_DAY) {
    return (SunPosition){.known = false};
  }
  int since_sunrise = (now - weather->sunrise) % SECONDS_PER_DAY;
  if (since_sunrise < 0) {
    since_sunrise += SECONDS_PER_DAY;
  }
  const bool night = since_sunrise >= day_length;
  return (SunPosition){
    .known = true,
    .night = night,
    .elapsed = night ? since_sunrise - day_length : since_sunrise,
    .length = night ? SECONDS_PER_DAY - day_length : day_length,
  };
}

void parts_draw_centered(GContext *ctx, const char *text, GFont font, int top, int height,
                              int width) {
  graphics_draw_text(ctx, text, font, GRect(FACE_CENTER_X - width / 2, top, width, height),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
}

void parts_format_clock(char *buffer, size_t size, time_t time) {
  strftime(buffer, size, clock_is_24h_style() ? "%H:%M" : "%I:%M", localtime(&time));
}

void parts_draw_weather(GContext *ctx, const Weather *weather, time_t now,
                        GTextAlignment alignment, int x, int center_y) {
  const SunPosition sun = parts_sun_position(weather, now);
  const bool night = sun.known && sun.night;
  const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
  char text[8];
  snprintf(text, sizeof(text), "%d°", weather->temperature);
  const GSize text_size = graphics_text_layout_get_content_size(
    text, font, GRect(0, 0, 100, 32), GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft);

  // The clearance is half the width of the icon, so the pair stays centred whatever the weather.
  const bool has_icon = weather->code != WEATHER_UNKNOWN;
  const int half_icon = icons_weather_clearance(weather->code, night);
  const int icon_width = has_icon ? 2 * half_icon + WEATHER_TEXT_GAP : 0;
  const int left = alignment == GTextAlignmentLeft ? x : x - (icon_width + text_size.w) / 2;
  if (has_icon) {
    icons_draw_weather(ctx, GPoint(left + half_icon, center_y), weather->code, night, GColorBlack);
  }
  graphics_draw_text(ctx, text, font, GRect(left + icon_width, center_y - 17, text_size.w, 32),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

void parts_draw_date(GContext *ctx, time_t now, int top) {
  char text[24];
  const struct tm *today = localtime(&now);
  snprintf(text, sizeof(text), "%s %d %s", PARTS_WEEKDAYS[today->tm_wday], today->tm_mday,
           MONTHS[today->tm_mon]);
  parts_draw_centered(ctx, text, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD), top, 32, 200);
}

bool parts_event_is_running(const CalendarEvent *event, time_t now) {
  return event->state == EVENT_SET && !event->all_day && event->start <= now && now < event->end;
}

// The eye sees green as much lighter than red, and blue as darker.
static int prv_lightness(GColor color) {
  return 2 * color.r + 5 * color.g + color.b;
}

static GColor prv_pale(GColor color) {
  while (prv_lightness(color) < PALE_LIGHTNESS) {
    color.r = color.r < 3 ? color.r + 1 : 3;
    color.g = color.g < 3 ? color.g + 1 : 3;
    color.b = color.b < 3 ? color.b + 1 : 3;
  }
  return color;
}

GColor parts_slot_color(const TimeSlot *slot, GColor theme_color) {
  GColor color;
  if (slot->is_work) {
    color = theme_color;
    // A light colour would fade into the white behind the block.
    while (gcolor_equal(gcolor_legible_over(color), GColorBlack)) {
      color.r = color.r > 0 ? color.r - 1 : 0;
      color.g = color.g > 0 ? color.g - 1 : 0;
      color.b = color.b > 0 ? color.b - 1 : 0;
    }
  } else {
    const bool cool_theme = theme_color.b > theme_color.r;
    color = cool_theme ? GColorOrange : GColorBlue;
  }
  return slot->is_shown ? color : prv_pale(color);
}

static int prv_text_width(const char *text, GFont font) {
  return graphics_text_layout_get_content_size(text, font, GRect(0, 0, 2000, 32),
                                               GTextOverflowModeTrailingEllipsis,
                                               GTextAlignmentLeft).w;
}

static bool prv_promoted_next(const FaceState *state, time_t now) {
  return state->event.state == EVENT_SET && now >= state->event.end && state->next_event.start > now;
}

void parts_draw_event(GContext *ctx, const FaceState *state, time_t now, int top) {
  const CalendarEvent *event = &state->event;
  char text[sizeof(event->title) + 16];
  if (event->state == EVENT_UNAVAILABLE) {
    snprintf(text, sizeof(text), "Agenda indisponible");
  } else if (prv_promoted_next(state, now)) {
    char clock[8];
    parts_format_clock(clock, sizeof(clock), state->next_event.start);
    snprintf(text, sizeof(text), "%s · %s", clock, state->next_event.title);
  } else if (event->state == EVENT_NONE || now >= event->end) {
    snprintf(text, sizeof(text), "Rien de prévu");
  } else if (event->all_day || parts_event_is_running(event, now)) {
    snprintf(text, sizeof(text), "%s", event->title);
  } else {
    char clock[8];
    parts_format_clock(clock, sizeof(clock), event->start);
    snprintf(text, sizeof(text), "%s · %s", clock, event->title);
  }

  const GFont large = fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD);
  const GFont medium = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
  if (prv_text_width(text, large) <= TEXT_MAX_WIDTH) {
    parts_draw_centered(ctx, text, large, top, 32, TEXT_MAX_WIDTH);
  } else if (prv_text_width(text, medium) <= TEXT_MAX_WIDTH) {
    parts_draw_centered(ctx, text, medium, top + 2, 28, TEXT_MAX_WIDTH);
  } else {
    // On two lines.
    parts_draw_centered(ctx, text, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD), top - 1, 40,
                        TWO_LINES_WIDTH);
  }
}

static void prv_format_steps(char *buffer, size_t size, int steps) {
  if (steps < 0) {
    buffer[0] = '\0';
  } else if (steps >= 1000) {
    snprintf(buffer, size, "%d %03d pas", steps / 1000, steps % 1000);
  } else {
    snprintf(buffer, size, "%d pas", steps);
  }
}

void parts_format_status(char *buffer, size_t size, const FaceState *state, time_t now,
                         bool with_title) {
  const NextEvent *next = &state->next_event;
  if (!state->phone_connected) {
    snprintf(buffer, size, "hors ligne");
  } else if (state->bottom_line == BOTTOM_LINE_NOTHING) {
    buffer[0] = '\0';
  } else if (state->bottom_line == BOTTOM_LINE_NEXT_EVENT && next->start > now &&
             !prv_promoted_next(state, now)) {
    char clock[8];
    parts_format_clock(clock, sizeof(clock), next->start);
    if (with_title) {
      snprintf(buffer, size, "%s · %s", clock, next->title);
    } else {
      snprintf(buffer, size, "puis %s", clock);
    }
  } else {
    prv_format_steps(buffer, size, state->steps);
  }
}

void parts_draw_status(GContext *ctx, const FaceState *state, time_t now, int top) {
  char text[sizeof(state->next_event.title) + 16];
  parts_format_status(text, sizeof(text), state, now, true);
  parts_draw_centered(ctx, text,
                      fonts_get_system_font(state->phone_connected ? FONT_KEY_GOTHIC_18
                                                                   : FONT_KEY_GOTHIC_18_BOLD),
                      top, 24, STATUS_MAX_WIDTH);
}
