#ifndef COLORMAP_H
#define COLORMAP_H

#include <stdint.h>

#define TWILIGHT_SIZE (510)

#pragma pack(push, 1)
typedef struct {
  uint8_t r;
  uint8_t g;
  uint8_t b;
} rgb_t;
#pragma pack(pop)

rgb_t cmap(double val, double max_val);

#endif /* COLORMAP_H */
