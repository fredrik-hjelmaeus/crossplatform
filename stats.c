#include "stats.h"

Stats initStats(void)
{
  return (Stats){0};
}

void stats_addTexture(Stats* stats, int width, int height,
                      unsigned int bitsPerPixel, bool hasMipmaps)
{
    if(width <= 0 || height <= 0 || bitsPerPixel == 0) return;

    while(1)
    {
        size_t pixels = (size_t)width * (size_t)height;
        size_t bytes = (pixels * (size_t)bitsPerPixel + 7) / 8;
        stats->memory.textureBytes += bytes;

        if(!hasMipmaps || (width == 1 && height == 1)) break;

        width = width > 1 ? width / 2 : 1;
        height = height > 1 ? height / 2 : 1;
    }
}
