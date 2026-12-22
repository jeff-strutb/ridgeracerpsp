/* The library's plain functions over its two readers of sound pack headers. */
#include "sound/SoundPack.h"

/* @from 0x114a4c
   Returns the number of files in a pack file. */
int PackFileCount(const PackDataHeader *data)
{
    return CNuCPackFile_GetFileCount(data);
}

/* @from 0x114a70
   Returns file i's offset in a pack file. */
int PackFileOffset(const PackDataHeader *data, int i)
{
    return CNuCPackFile_GetFileOffset(data, i);
}

/* @from 0x114a9c
   Returns a pack file's unit size. */
int PackUnitSize(const PackDataHeader *data)
{
    return CNuCPackFile_GetUnitSize(data);
}

/* @from 0x114ac0
   Returns a preload pack's unit size. */
int PreloadUnitSize(const PreloadHeader *data)
{
    return CPackPreload_GetUnitSize(data);
}

/* @from 0x114ae4
   Returns a preload pack's stream count. */
int PreloadStreamCount(const PreloadHeader *data)
{
    return CPackPreload_GetStreamCount(data);
}

/* @from 0x114b08
   Returns a preload pack's size. */
int PreloadSize(const PreloadHeader *data)
{
    return CPackPreload_GetSize(data);
}

/* @from 0x114b2c
   Returns stream id's offset in a preload pack. */
int PreloadStreamOffset(const PreloadHeader *data, int id)
{
    return CPackPreload_GetStreamOffset(data, id);
}

