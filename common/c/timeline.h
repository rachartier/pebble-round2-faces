#pragma once

// The events around now, as blocks on a line. The window slides with the time, so now is always
// at the same place on the line and the events come to it.

#include <pebble.h>

#include "face_state.h"

typedef struct {
  int from;  // in pixels from the start of the line
  int to;
  GColor color;
  bool clipped_left;
  bool clipped_right;
} TimelineBlock;

// Finds the blocks of a line `length` pixels long, in the order to draw them. Returns how many
// there are, at most SCHEDULE_MAX_SLOTS.
int timeline_find_blocks(const FaceState *state, time_t now, int length, TimelineBlock *blocks);

#define TIMELINE_TICKS 4
#define TIMELINE_TICK_WIDTH 2
#define TIMELINE_TICK_LENGTH 4

// Finds where each full hour is on a line `length` pixels long.
void timeline_find_ticks(time_t now, int length, int ticks[TIMELINE_TICKS]);

// Where now is on a line `length` pixels long.
int timeline_now(int length);

// Draws the triangle that shows now. It points down at `tip`.
void timeline_draw_marker(GContext *ctx, GPoint tip, GColor color);
