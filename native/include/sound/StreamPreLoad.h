/* StreamPreLoad.h: the starts of tunes kept in memory (src/sound/StreamPreLoad.cpp). The game has
   the machinery and no such pack. */
#ifndef RR_SOUND_STREAMPRELOAD_H
#define RR_SOUND_STREAMPRELOAD_H

#include "sound/SoundFiles.h"

typedef struct CStreamPreLoad {
    const PreloadHeader *packHeader;
    char *buffer;
} CStreamPreLoad;
RR_SIZE32(CStreamPreLoad, 8);

void CStreamPreLoad_Init(CStreamPreLoad *self);
void CStreamPreLoad_Fini(CStreamPreLoad *self);
int CStreamPreLoad_SetBuff(CStreamPreLoad *self, int pack, void *buf);
int CStreamPreLoad_ResetBuff(CStreamPreLoad *self, int pack);
int CStreamPreLoad_SetHeader(CStreamPreLoad *self, int pack, const PreloadHeader *header);
int CStreamPreLoad_IsHeaderRegistered(CStreamPreLoad *self, int pack);
int CStreamPreLoad_GetUnitSize(CStreamPreLoad *self, int pack);
int CStreamPreLoad_GetStreamNum(CStreamPreLoad *self, int pack);
int CStreamPreLoad_GetPackSize(CStreamPreLoad *self, int pack);
void *CStreamPreLoad_SearchBuffAddr(CStreamPreLoad *self, int pack, int stream);

#endif
