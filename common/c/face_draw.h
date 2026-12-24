#pragma once

#include <pebble.h>

#include "face_state.h"

void face_draw(GContext *ctx, const FaceState *state, time_t now);
