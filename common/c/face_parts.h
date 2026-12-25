#pragma once

// What the faces of this folder have in common when drawing.

#include <pebble.h>

#include "face_state.h"

#define FACE_CENTER_X 130

typedef struct {
  bool known;
  bool night;
  int elapsed;  // seconds since the current day or night began
  int length;   // seconds it lasts
} SunPosition;

extern const char *const PARTS_WEEKDAYS[7];

SunPosition parts_sun_position(const Weather *weather, time_t now);

// False when the phone has been silent for so long that the weather may be wrong.
bool parts_weather_is_fresh(const Weather *weather, time_t now);

void parts_format_clock(char *buffer, size_t size, time_t time);

void parts_draw_centered(GContext *ctx, const char *text, GFont font, int top, int height,
                         int width);

// Draws the weather icon, when there is one, and the temperature side by side. `x` is the middle
// of the pair, or its left end with GTextAlignmentLeft.
void parts_draw_weather(GContext *ctx, const Weather *weather, time_t now,
                        GTextAlignment alignment, int x, int center_y);

// Draws the date, such as "JEU 24 DÉC".
void parts_draw_date(GContext *ctx, time_t now, int top);

bool parts_event_is_running(const CalendarEvent *event, time_t now);

// The theme colour for work and an opposite one for the rest, pale unless the face writes the
// event. Stays visible on white.
GColor parts_slot_color(const TimeSlot *slot, GColor theme_color);

// Draws the event, or why there is none, in the largest font that fits.
void parts_draw_event(GContext *ctx, const CalendarEvent *event, time_t now, int top);

// Writes what the user chose for the bottom line, or that the phone is out of reach: the rest of
// the face may then be wrong. `with_title` tells whether there is room for the title of an event.
void parts_format_status(char *buffer, size_t size, const FaceState *state, time_t now,
                         bool with_title);

void parts_draw_status(GContext *ctx, const FaceState *state, time_t now, int top);
