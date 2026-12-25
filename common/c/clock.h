#pragma once

#include <pebble.h>

void clock_load(void);
void clock_unload(void);

// Draws digits and colons, such as "13:17", centred on `center_x`, with their top on the row `top`.
void clock_draw(GContext *ctx, const char *text, GColor color, int center_x, int top);
