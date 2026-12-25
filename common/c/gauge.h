#pragma once

#include <pebble.h>

// Draws the battery charge small, along the bottom edge of the screen: a round-ended arc, then a
// thin rail. `inside_ring` leaves room for the day ring. `background` is the plain colour already there, to smooth the edges.
void gauge_draw(GContext *ctx, int battery_percent, bool inside_ring, GColor ink, GColor background);
