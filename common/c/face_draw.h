#pragma once

#include <pebble.h>

#include "face_state.h"

void face_draw(GContext *ctx, const FaceState *state, GFont clock_font, time_t now);
