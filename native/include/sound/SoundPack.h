/* SoundPack.h: reading the two kinds of sound pack headers (src/sound/SoundPack.cpp,
   NuCPackFile.cpp, PackPreload.cpp): a pack of tunes, and a pack of the starts of tunes that stay
   in memory. The two readers have no state. */
#ifndef RR_SOUND_SOUNDPACK_H
#define RR_SOUND_SOUNDPACK_H

#include "sound/SoundFiles.h"

int CNuCPackFile_GetFileCount(const PackDataHeader *h);
/* What a tune of the pack is opened by. The original gives the byte where it starts in the pack
   file; here the tunes are tracks by number, so it is the number itself, or -1 for none. */
int CNuCPackFile_GetFileOffset(const PackDataHeader *h, int fileNo);
int CNuCPackFile_GetUnitSize(const PackDataHeader *h);

int CPackPreload_GetUnitSize(const PreloadHeader *h);
int CPackPreload_GetStreamCount(const PreloadHeader *h);
int CPackPreload_GetSize(const PreloadHeader *h);
int CPackPreload_GetStreamOffset(const PreloadHeader *h, int id);

int PackFileCount(const PackDataHeader *data);
int PackFileOffset(const PackDataHeader *data, int i);
int PackUnitSize(const PackDataHeader *data);
int PreloadUnitSize(const PreloadHeader *data);
int PreloadStreamCount(const PreloadHeader *data);
int PreloadSize(const PreloadHeader *data);
int PreloadStreamOffset(const PreloadHeader *data, int id);

#endif
