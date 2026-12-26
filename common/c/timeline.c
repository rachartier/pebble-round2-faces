#include "timeline.h"

#include "face_parts.h"

#define WINDOW_SECONDS (4 * SECONDS_PER_HOUR)
// Keeps the start of an event in progress in sight.
#define PAST_SECONDS (30 * SECONDS_PER_MINUTE)

#define MIN_BLOCK_LENGTH 3
// Separates events that follow each other.
#define BLOCK_GAP 3
#define MARKER_SIZE 6

static int prv_position(time_t time, time_t window_start, int length) {
  const int elapsed = time - window_start;
  if (elapsed <= 0) {
    return 0;
  }
  return elapsed >= WINDOW_SECONDS ? length : length * elapsed / WINDOW_SECONDS;
}

int timeline_find_blocks(const FaceState *state, time_t now, int length, TimelineBlock *blocks) {
  const time_t window_start = now - PAST_SECONDS;
  TimelineBlock shown;
  bool has_shown = false;
  int count = 0;
  for (int i = 0; i < state->schedule.count; i++) {
    const TimeSlot *slot = &state->schedule.slots[i];
    if (slot->end <= now || slot->start >= window_start + WINDOW_SECONDS) {
      continue;
    }
    int from = prv_position(slot->start, window_start, length);
    int to = prv_position(slot->end, window_start, length) - BLOCK_GAP;
    if (to < from + MIN_BLOCK_LENGTH) {
      to = from + MIN_BLOCK_LENGTH;
    }
    if (to > length) {
      to = length;
      if (from > length - MIN_BLOCK_LENGTH) {
        from = length - MIN_BLOCK_LENGTH;
      }
    }
    const TimelineBlock block = {
      .from = from,
      .to = to,
      .color = parts_slot_color(slot, state->theme_color),
    };
    if (slot->is_shown) {
      shown = block;
      has_shown = true;
    } else {
      blocks[count++] = block;
    }
  }
  if (has_shown) {
    // Last, to stay in sight when events overlap.
    blocks[count++] = shown;
  }
  return count;
}

bool timeline_tick_is_free(const TimelineBlock *blocks, int count, int tick) {
  for (int i = 0; i < count; i++) {
    if (tick + TIMELINE_TICK_WIDTH > blocks[i].from && tick < blocks[i].to) {
      return false;
    }
  }
  return true;
}

void timeline_find_ticks(time_t now, int length, int ticks[TIMELINE_TICKS]) {
  const time_t window_start = now - PAST_SECONDS;
  const struct tm *local = localtime(&window_start);
  const int since_hour = local->tm_min * SECONDS_PER_MINUTE + local->tm_sec;
  const int until_hour = (SECONDS_PER_HOUR - since_hour) % SECONDS_PER_HOUR;
  for (int i = 0; i < TIMELINE_TICKS; i++) {
    ticks[i] = prv_position(window_start + until_hour + i * SECONDS_PER_HOUR, window_start, length);
  }
}

int timeline_now(int length) {
  return length * PAST_SECONDS / WINDOW_SECONDS;
}

void timeline_draw_marker(GContext *ctx, GPoint tip, GColor color) {
  graphics_context_set_fill_color(ctx, color);
  for (int i = 0; i < MARKER_SIZE; i++) {
    const int width = 2 * i + 1;
    graphics_fill_rect(ctx, GRect(tip.x - i, tip.y - 1 - i, width, 1), 0, GCornerNone);
  }
}
