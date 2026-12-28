#pragma once

#include <pebble.h>

#define HORIZON_WIDTH 260

// Fills the sky and the ground of a 260x260 screen, separated by a black line. `hanging` holds,
// for each column, the colour of the block that hangs under the line, or GColorClear.
// `density` holds 0..SMOOTH_UNIT for diagonal hatching of clipped edges.
void horizon_draw(GContext *ctx, GColor sky, const GColor hanging[HORIZON_WIDTH],
                  const uint8_t density[HORIZON_WIDTH]);

// The row of the middle of the line.
int horizon_y(int x);
