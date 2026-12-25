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
  char title[128];
  time_t start;
  time_t end;
  bool all_day;
} CalendarEvent;

typedef struct {
  Weather weather;
  CalendarEvent event;
  int steps;  // -1 when health data is not accessible
  int battery_percent;
  bool phone_connected;
  bool bottom_covered;  // by Pebble's preview of the next event, from row 162 to row 218
  GColor theme_color;
  bool night_sky;  // whether the sky turns dark at night; only Horizon has a sky
} FaceState;
