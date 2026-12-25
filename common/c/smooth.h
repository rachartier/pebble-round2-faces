#pragma once

// Smooths edges by hand: Pebble leaves them jagged at this size.

#include <pebble.h>

// Parts of a pixel, and shares of a pixel that a shape covers.
#define SMOOTH_UNIT 16

uint32_t smooth_isqrt(uint32_t value);

// Lays `over` on `under`, covering from 0 to SMOOTH_UNIT of the pixel.
GColor smooth_mix(GColor under, GColor over, int coverage);
