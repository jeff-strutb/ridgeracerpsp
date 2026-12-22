/* StreamData.h: the music pack's header, and the tunes' starts that go with it
   (src/sound/StreamData.cpp). */
#ifndef RR_SOUND_STREAMDATA_H
#define RR_SOUND_STREAMDATA_H

#include "sound/SoundFiles.h"
#include "sound/StreamPreLoad.h"

typedef struct CStreamData {
    const PackDataHeader *packHeader;
    CStreamPreLoad *preLoad;
} CStreamData;
RR_SIZE32(CStreamData, 8);

extern CStreamData *g_streamData;               /* the stream manager's */
extern const int32_t g_packIsFixed[1];          /* packs whose files are known without a header: none */
extern const char *const g_packPrefixes[1];

void CStreamData_Init(CStreamData *self);
void CStreamData_Fini(CStreamData *self);
int CStreamData_SetPackHeader(CStreamData *self, int pack, const PackDataHeader *header);
int CStreamData_GetFileNum(CStreamData *self, int pack);
/* What nuSoundStreamStart takes for a file of the pack: its number, or -1. */
int CStreamData_GetOffset(CStreamData *self, int pack, int file);
int CStreamData_GetFileName(CStreamData *self, int pack, int file, char *out);
int CStreamData_PreLoadSetBuff(CStreamData *self, int pack, void *buf);
int CStreamData_PreLoadResetBuff(CStreamData *self, int pack);
int CStreamData_PreLoadIsHeaderRegistered(CStreamData *self, int pack);
int CStreamData_PreLoadSetHeader(CStreamData *self, int pack, const PreloadHeader *header);
int CStreamData_PreLoadGetUnitSize(CStreamData *self, int pack);
int CStreamData_PreLoadGetStreamNum(CStreamData *self, int pack);
int CStreamData_PreLoadGetPackSize(CStreamData *self, int pack);
void *CStreamData_PreLoadSearchBuff(CStreamData *self, int pack, int stream);

int FixedPackFileCount(int pack);
const char *FixedPackFileName(int pack, int file);

#endif
