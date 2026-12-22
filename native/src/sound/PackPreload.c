/* The reader of the header of a pack of tunes' starts kept in memory. */
#include "sound/SoundPack.h"

/* @from 0x114bfc
   Returns the pack's unit size, or -1 without a header. */
int CPackPreload_GetUnitSize(const PreloadHeader *h)
{
    if (h == 0)
        return -1;
    return h->unitSize;
}

/* @from 0x114c30
   Returns the pack's stream count, or -1 without a header. */
int CPackPreload_GetStreamCount(const PreloadHeader *h)
{
    if (h == 0)
        return -1;
    return h->count;
}

/* @from 0x114c64
   Returns the pack's size (unit size times count), or -1 without a header. */
int CPackPreload_GetSize(const PreloadHeader *h)
{
    if (h == 0)
        return -1;
    return h->unitSize * h->count;
}

/* @from 0x114ca4
   Returns stream id's offset in the pack (its index times the unit size), or
   -1 without a header, for a negative id or an id not in the pack. */
int CPackPreload_GetStreamOffset(const PreloadHeader *h, int id)
{
    int i;

    if (h == 0)
        return -1;
    if (id < 0)
        return -1;
    for (i = 0; i < h->count; i++)
        if (id == h->ids[i])
            return h->unitSize * i;
    return -1;
}
