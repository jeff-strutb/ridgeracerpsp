/* MemoryStats.h: the heap monitor. Nothing shows its numbers. */
#ifndef SYSTEM_MEMORYSTATS_H
#define SYSTEM_MEMORYSTATS_H

#include "rr/rr_types.h"

typedef struct CMemoryStats {
    int32_t top;
    int32_t info[10];                   /* arena, blocks, bytes in use ... of the C library's heap */
} CMemoryStats;
RR_SIZE32(CMemoryStats, 0x2c);
extern CMemoryStats g_memoryStats;

void CMemoryStats_InitHeapStats(CMemoryStats *self);
void CMemoryStats_UpdateHeapStats(CMemoryStats *self);

#endif
