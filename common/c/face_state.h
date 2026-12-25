#pragma once

#include <pebble.h>

// Mirrors WEATHER_CODES in js/readings.js.
typedef enum {
  WEATHER_UNKNOWN = 0,
  WEATHER_SUN = 1,
  WEATHER_PARTLY_CLOUDY = 2,
  WEATHER_CLOUDY = 3,
  WEATHER_RAIN = 4,
  WEATHER_SNOW = 5,
} WeatherCode;

// Mirrors the EVENT_* states in js/readings.js.
typedef enum {
  EVENT_UNAVAILABLE = 0,
  EVENT_NONE = 1,
  EVENT_SET = 2,
} EventState;

typedef struct {
  time_t received_at;  // 0 until the phone has sent any weather
  WeatherCode code;
  int temperature;
  time_t sunrise;  // both 0 when the weather provider gives no sun times
  time_t sunset;
} Weather;

typedef struct {
  EventState state;
  char title[192];
  time_t start;
  time_t end;
  bool all_day;
} CalendarEvent;

#define SCHEDULE_MAX_SLOTS 10

// Also how js/readings.js packs it.
typedef struct {
  int32_t start;
  int32_t end;
  uint8_t is_work;   // whether it comes from the work calendar of the user
  uint8_t is_shown;  // whether it is the event that the face also writes
  uint8_t unused[2];
} TimeSlot;

// The events of the next hours, and the one in progress, without the all-day ones.
typedef struct {
  int count;
  TimeSlot slots[SCHEDULE_MAX_SLOTS];
} Schedule;

// The event that starts after the one of CalendarEvent.
typedef struct {
  time_t start;  // 0 when there is none
  char title[96];
} NextEvent;

// Mirrors BOTTOM_LINE in js/settings.js.
typedef enum {
  BOTTOM_LINE_STEPS = 0,
  BOTTOM_LINE_NEXT_EVENT = 1,
  BOTTOM_LINE_NOTHING = 2,
} BottomLine;

typedef struct {
  Weather weather;
  CalendarEvent event;
  NextEvent next_event;
  Schedule schedule;
  int steps;  // -1 when health data is not accessible
  int battery_percent;
  bool phone_connected;
  bool bottom_covered;  // by Pebble's preview of the next event, from row 162 to row 218
  GColor theme_color;
  bool show_agenda;  // as blocks; the event is written in any case
  bool night_sky;    // whether the sky turns dark at night; only Horizon has a sky
  BottomLine bottom_line;
} FaceState;
