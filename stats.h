#ifndef STATS_H
#define STATS_H

#include <stddef.h>
#include <stdbool.h>

typedef struct FrameStats {
    unsigned int meshDrawCalls;
    unsigned int uiMeshDrawCalls;
    unsigned int textDrawCalls;
    unsigned int shadowDrawCalls;
} FrameStats;

typedef struct MemoryStats {
    size_t textureBytes; // estimation
    size_t cpuBytes;
} MemoryStats;

typedef struct GpuStats {
    double totalMilliseconds;
    double elapsedSeconds;
    unsigned int sampleCount;
} GpuStats;

typedef struct Stats {
    FrameStats frame;
    MemoryStats memory;
    GpuStats gpu;
} Stats;

Stats initStats(void);

// Adds nominal storage for one uncompressed 2D image and its optional mip chain.
// This does not measure driver allocation, padding or metadata.
void stats_addTexture(Stats* stats, int width, int height,
                      unsigned int bitsPerPixel, bool hasMipmaps);

#endif
