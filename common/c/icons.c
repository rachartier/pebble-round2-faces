#include "icons.h"

// Side of a cell in pixels, the same in every icon so that their lines are equally thick.
#define CELL 2

typedef struct {
  int width;
  int height;
  const char *const *rows;  // any character but a space is a white cell
} Sprite;

static const char *const SUN_ROWS[] = {
  "   ooo   ",
  " ooooooo ",
  " ooooooo ",
  "ooooooooo",
  "ooooooooo",
  "ooooooooo",
  " ooooooo ",
  " ooooooo ",
  "   ooo   ",
};
static const Sprite SUN = {9, 9, SUN_ROWS};

// The sun that shows behind the cloud.
static const char *const SMALL_SUN_ROWS[] = {
  "  ooo  ",
  " ooooo ",
  "ooooooo",
  "ooooooo",
  "ooooooo",
  " ooooo ",
  "  ooo  ",
};
static const Sprite SMALL_SUN = {7, 7, SMALL_SUN_ROWS};

static const char *const MOON_ROWS[] = {
  "      ooo     ",
  "    oooo      ",
  "   oooo       ",
  "  ooooo       ",
  " ooooo        ",
  " ooooo        ",
  "oooooo        ",
  "oooooo        ",
  "ooooooo       ",
  "oooooooo      ",
  " oooooooooo oo",
  " ooooooooooooo",
  "  ooooooooooo ",
  "   ooooooooo  ",
  "     ooooo    ",
};
static const Sprite MOON = {14, 15, MOON_ROWS};

// The moon that shows behind the cloud.
static const char *const SMALL_MOON_ROWS[] = {
  "   ooo   ",
  " oooo    ",
  " ooo     ",
  "oooo     ",
  "oooo     ",
  "ooooo    ",
  " ooooooo ",
  " ooooooo ",
  "   ooo   ",
};
static const Sprite SMALL_MOON = {9, 9, SMALL_MOON_ROWS};

static const char *const CLOUD_ROWS[] = {
  "      oooo      ",
  "    oooooooo    ",
  "    ooooooooo   ",
  "  ooooooooooooo ",
  " ooooooooooooooo",
  "oooooooooooooooo",
  "oooooooooooooooo",
  " oooooooooooooo ",
};
static const Sprite CLOUD = {16, 8, CLOUD_ROWS};

// Cells of the 8 sun rays, relative to the centre cell.
static const GPoint SUN_RAYS[] = {
  {7, 0}, {8, 0}, {-7, 0}, {-8, 0}, {0, 7}, {0, 8}, {0, -7}, {0, -8},
  {5, 5}, {6, 6}, {-5, 5}, {-6, 6}, {5, -5}, {6, -6}, {-5, -5}, {-6, -6},
};
static const GPoint SMALL_SUN_RAYS[] = {
  {6, 0}, {7, 0}, {-6, 0}, {-7, 0}, {0, 6}, {0, 7}, {0, -6}, {0, -7},
  {4, 4}, {5, 5}, {-4, 4}, {-5, 5}, {4, -4}, {5, -5}, {-4, -4}, {-5, -5},
};

// Drops and flakes, in cells below the cloud.
static const GPoint RAIN[] = {{1, 0}, {5, 0}, {9, 0}, {13, 0}, {3, 3}, {7, 3}, {11, 3}};
static const GPoint SNOW[] = {{1, 0}, {6, 0}, {11, 0}, {3, 3}, {8, 3}, {13, 3}};

static bool prv_is_filled(const Sprite *sprite, int column, int row) {
  return row >= 0 && row < sprite->height && column >= 0 && column < sprite->width &&
         sprite->rows[row][column] != ' ';
}

static bool prv_is_outline(const Sprite *sprite, int column, int row) {
  return prv_is_filled(sprite, column - 1, row) || prv_is_filled(sprite, column + 1, row) ||
         prv_is_filled(sprite, column, row - 1) || prv_is_filled(sprite, column, row + 1);
}

static GPoint prv_origin(const Sprite *sprite, GPoint center) {
  return GPoint((2 * center.x - sprite->width * CELL + 1) >> 1,
                (2 * center.y - sprite->height * CELL + 1) >> 1);
}

static void prv_draw_sprite(GContext *ctx, const Sprite *sprite, GPoint center) {
  const GPoint origin = prv_origin(sprite, center);
  for (int row = -1; row <= sprite->height; row++) {
    for (int column = -1; column <= sprite->width; column++) {
      if (prv_is_filled(sprite, column, row)) {
        graphics_context_set_fill_color(ctx, GColorWhite);
      } else if (prv_is_outline(sprite, column, row)) {
        graphics_context_set_fill_color(ctx, GColorBlack);
      } else {
        continue;
      }
      graphics_fill_rect(ctx, GRect(origin.x + column * CELL, origin.y + row * CELL, CELL, CELL),
                         0, GCornerNone);
    }
  }
}

static void prv_draw_sun(GContext *ctx, const Sprite *disc, const GPoint *rays, size_t ray_count,
                         GPoint center) {
  const GPoint origin = prv_origin(disc, center);
  graphics_context_set_fill_color(ctx, GColorBlack);
  for (size_t i = 0; i < ray_count; i++) {
    graphics_fill_rect(ctx, GRect(origin.x + (rays[i].x + disc->width / 2) * CELL,
                                  origin.y + (rays[i].y + disc->height / 2) * CELL, CELL, CELL),
                       0, GCornerNone);
  }
  prv_draw_sprite(ctx, disc, center);
}

static void prv_draw_falling(GContext *ctx, GPoint center, const GPoint *cells, size_t count,
                             GSize size, GColor color) {
  prv_draw_sprite(ctx, &CLOUD, GPoint(center.x, center.y - 6));
  graphics_context_set_fill_color(ctx, color);
  for (size_t i = 0; i < count; i++) {
    graphics_fill_rect(ctx, GRect(center.x - 14 + cells[i].x * 2, center.y + 6 + cells[i].y * 2,
                                  size.w, size.h),
                       0, GCornerNone);
  }
}

int icons_weather_clearance(WeatherCode code, bool night) {
  switch (code) {
    case WEATHER_SUN:
      return night ? 18 : 20;
    case WEATHER_PARTLY_CLOUDY:
      return night ? 22 : 24;
    case WEATHER_CLOUDY:
    case WEATHER_RAIN:
    case WEATHER_SNOW:
      return 22;
    case WEATHER_UNKNOWN:
      break;
  }
  return 13;
}

void icons_draw_weather(GContext *ctx, GPoint center, WeatherCode code, bool night, GColor mark) {
  switch (code) {
    case WEATHER_SUN:
      if (night) {
        prv_draw_sprite(ctx, &MOON, center);
      } else {
        prv_draw_sun(ctx, &SUN, SUN_RAYS, ARRAY_LENGTH(SUN_RAYS), center);
      }
      break;
    case WEATHER_PARTLY_CLOUDY:
      if (night) {
        prv_draw_sprite(ctx, &SMALL_MOON, GPoint(center.x + 8, center.y - 6));
      } else {
        prv_draw_sun(ctx, &SMALL_SUN, SMALL_SUN_RAYS, ARRAY_LENGTH(SMALL_SUN_RAYS),
                     GPoint(center.x + 8, center.y - 6));
      }
      prv_draw_sprite(ctx, &CLOUD, GPoint(center.x - 2, center.y + 4));
      break;
    case WEATHER_CLOUDY:
      prv_draw_sprite(ctx, &CLOUD, center);
      break;
    case WEATHER_RAIN:
      prv_draw_falling(ctx, center, RAIN, ARRAY_LENGTH(RAIN), GSize(2, 4), mark);
      break;
    case WEATHER_SNOW:
      prv_draw_falling(ctx, center, SNOW, ARRAY_LENGTH(SNOW), GSize(4, 4), mark);
      break;
    case WEATHER_UNKNOWN:
      graphics_context_set_fill_color(ctx, GColorBlack);
      graphics_fill_circle(ctx, center, 9);
      graphics_context_set_fill_color(ctx, GColorWhite);
      graphics_fill_circle(ctx, center, 7);
      break;
  }
}
