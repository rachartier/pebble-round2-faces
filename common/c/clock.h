#pragma once

#include <pebble.h>

void clock_load(void);
void clock_unload(void);

// Draws a time such as "13:17", centred, with the top of its digits on the row `top`.
void clock_draw(GContext *ctx, const char *text, GColor color, int top);
