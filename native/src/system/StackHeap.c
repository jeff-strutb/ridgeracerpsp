/* A memory block, given or allocated here, that is handed out from both ends. Each end can be
   marked and later released back to its mark; a reset returns both ends to the block's limits. */
#include <stdlib.h>
#include "system/StackHeap.h"

/* @from 0x0995e0
   Sets the heap up on a block of the given size. Without a block it allocates one and owns it. */
void StackHeapInit(StackHeap *h, int size, char *block)
{
    if (!block) {
        block = malloc((size_t)size);
        h->owned = block;
    }
    h->size = size;
    h->base = block;
    h->limit = block + size;
    h->end[0] = h->base;
    h->end[1] = h->limit;
}

/* @from 0x099640
   Frees the block if the heap owns it, and clears the ends. */
void StackHeapFree(StackHeap *h)
{
    if (h->owned) {
        free(h->owned);
        h->owned = NULL;
        h->end[1] = NULL;
        h->end[0] = NULL;
    }
}

/* @from 0x099684
   Takes size bytes from the bottom end or from the top end; returns where they start. */
char *StackHeapAlloc(StackHeap *h, int size, int fromTop)
{
    char *p;

    if (fromTop) {
        h->end[1] -= size;
        p = h->end[1];
    } else {
        p = h->end[0];
        h->end[0] = p + size;
    }
    return p;
}

/* @from 0x0996b0
   How far one end has grown. */
HeapMark StackHeapMark(StackHeap *h, int side)
{
    HeapMark m = { side, h->end[side] };

    return m;
}

/* @from 0x0996cc
   The free space between the two ends. */
int StackHeapFreeSpace(StackHeap *h)
{
    return (int)(h->end[1] - h->end[0]);
}

/* @from 0x0996dc
   Releases an end back to a mark. */
void StackHeapRelease(StackHeap *h, HeapMark m)
{
    h->end[m.side] = m.pos;
}

/* @from 0x0996fc
   Returns both ends to the block's limits. */
void StackHeapReset(StackHeap *h)
{
    h->end[0] = h->base;
    h->end[1] = h->limit;
}

/* @from 0x099710
   A check that does nothing. */
void StackHeapCheck(StackHeap *h)
{
    (void)h;
}
