#pragma once

#include <pebble.h>

// Fills the sky and the ground of a 260x260 screen, separated by the battery gauge: a black line
// with a rounded end for the charge, lying on a thinner grey rail.
void horizon_draw(GContext *ctx, GColor sky, int battery_percent);
