#ifndef STATS_H
#define STATS_H

#include <stddef.h>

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

typedef struct Stats {
    FrameStats frame;
    MemoryStats memory;
} Stats;

Stats initStats(void);

#endif
