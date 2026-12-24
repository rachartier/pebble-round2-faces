#pragma once

#include <pebble.h>

#include "face_state.h"

// Distance from the centre of the icon at which other shapes can start without crowding it.
int icons_weather_clearance(WeatherCode code, bool night);

// Draws the weather centred on a point: the sun, or the moon at night, when the sky is clear.
// `mark` colours the rain and snow, so it has to stand out from the sky.
void icons_draw_weather(GContext *ctx, GPoint center, WeatherCode code, bool night, GColor mark);
