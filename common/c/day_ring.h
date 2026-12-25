#pragma once

// The events of the next hours around the edge of the screen, placed as the hour hand of an
// analogue clock would be.

#include <pebble.h>

#include "face_state.h"

// Needs a white background.
void day_ring_draw(GContext *ctx, const FaceState *state, time_t now);
