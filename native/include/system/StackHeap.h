/* StackHeap.h: a memory block handed out from both ends. */
#ifndef SYSTEM_STACKHEAP_H
#define SYSTEM_STACKHEAP_H

#include "rr/rr_types.h"

typedef struct StackHeap {
    int32_t size;
    char *owned;                /* the block when the heap allocated it itself */
    char *base;
    char *limit;
    char *end[2];               /* how far the bottom and the top end have grown */
} StackHeap;
RR_SIZE32(StackHeap, 0x18);

/* How far one end had grown. */
typedef struct HeapMark {
    int32_t side;               /* 0 the bottom end, 1 the top end */
    char *pos;
} HeapMark;
RR_SIZE32(HeapMark, 0x8);

/* Without a block it allocates one. */
void StackHeapInit(StackHeap *h, int size, char *block);
void StackHeapFree(StackHeap *h);
char *StackHeapAlloc(StackHeap *h, int size, int fromTop);
HeapMark StackHeapMark(StackHeap *h, int side);
int  StackHeapFreeSpace(StackHeap *h);
void StackHeapRelease(StackHeap *h, HeapMark m);
void StackHeapReset(StackHeap *h);
void StackHeapCheck(StackHeap *h);              /* empty */

#endif
