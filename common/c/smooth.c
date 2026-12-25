#include "smooth.h"

uint32_t smooth_isqrt(uint32_t value) {
  uint32_t root = 0;
  for (uint32_t bit = 1u << 30; bit != 0; bit >>= 2) {
    if (value >= root + bit) {
      value -= root + bit;
      root = (root >> 1) + bit;
    } else {
      root >>= 1;
    }
  }
  return root;
}

static int prv_mix_channel(int under, int over, int coverage) {
  return (under * (SMOOTH_UNIT - coverage) + over * coverage + SMOOTH_UNIT / 2) / SMOOTH_UNIT;
}

GColor smooth_mix(GColor under, GColor over, int coverage) {
  return (GColor){
    .a = 3,
    .r = prv_mix_channel(under.r, over.r, coverage),
    .g = prv_mix_channel(under.g, over.g, coverage),
    .b = prv_mix_channel(under.b, over.b, coverage),
  };
}
