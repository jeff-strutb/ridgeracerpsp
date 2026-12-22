/* The reader of a sound pack's header. The names of the tunes' files are gone: the tunes are tracks by
   number (see SoundPack.h). */
#include "sound/SoundPack.h"

/* @from 0x115800
   Returns the pack's file count, or -1 for a null header. */
int CNuCPackFile_GetFileCount(const PackDataHeader *h)
{
    if (h == 0)
        return -1;
    return h->count;
}

/* @from 0x115834
   What file fileNo is opened by, or -1 for a null header or a file number outside 0 to
   the count. */
int CNuCPackFile_GetFileOffset(const PackDataHeader *h, int fileNo)
{
    if (h == 0)
        return -1;
    if (fileNo < 0 || fileNo >= h->count)
        return -1;
    return fileNo;
}

/* @from 0x1158a4
   Returns the pack's unit size, or -1 for a null header. */
int CNuCPackFile_GetUnitSize(const PackDataHeader *h)
{
    if (h == 0)
        return -1;
    return h->unitSize;
}
