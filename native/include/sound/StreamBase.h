/* StreamBase.h: Stream::CStreamBase, one streamed sound (src/sound/StreamBase.cpp): starting,
   readying, fading, pausing and stopping it, its cursor, and cross fades between two channels,
   which the game with its one channel never makes. */
#ifndef RR_SOUND_STREAMBASE_H
#define RR_SOUND_STREAMBASE_H

#include "rr/rr_types.h"

typedef struct CStreamBase CStreamBase;

typedef struct CStreamBaseVtbl {
    void (*Fini)(CStreamBase *self);
    void (*Delete)(CStreamBase *self);
} CStreamBaseVtbl;
RR_SIZE32(CStreamBaseVtbl, 8);

struct CStreamBase {
    const CStreamBaseVtbl *vt;
    int32_t defaultChannel;
    int32_t channel;            /* the stream channel in use */
    int32_t dataId;             /* the tune selected, as the library takes it */
    char    packName[256];
    int32_t preloadSize;
    int32_t entry;              /* the pack's entry selected */
    int32_t packInUse;
    int32_t crossFadeMode;
    int32_t otherChannel;
};
RR_SIZE32(CStreamBase, 0x124);
RR_OFF32(CStreamBase, packName, 0x10);
RR_OFF32(CStreamBase, preloadSize, 0x110);
RR_OFF32(CStreamBase, otherChannel, 0x120);

extern const CStreamBaseVtbl CStreamBase_vtbl;
extern const int32_t g_packHeaderFlags[1];
extern const char *const g_packFileNames[1];

void CStreamBase_Init(CStreamBase *self);
void CStreamBase_Fini(CStreamBase *self);
void CStreamBase_Delete(CStreamBase *self);
int CStreamBase_Setup(CStreamBase *self, int ch, int pack);
int CStreamBase_SelectChannel(CStreamBase *self, int ch);
int CStreamBase_SelectPack(CStreamBase *self, int pack);
/* a: the entry of the pack. Fades are in milliseconds, cursors in samples. 0, or -1. */
int CStreamBase_Start(CStreamBase *self, int a);
int CStreamBase_Ready(CStreamBase *self, int a);
int CStreamBase_StartFadeIn(CStreamBase *self, int a, int fade);
int CStreamBase_StartPreloaded(CStreamBase *self, int a, const void *buf);
int CStreamBase_StartFadeInPreloaded(CStreamBase *self, int a, int fade, const void *buf);
int CStreamBase_StartAt(CStreamBase *self, int a, int cursor);
int CStreamBase_ReadyAt(CStreamBase *self, int a, int cursor);
int CStreamBase_StartFadeInAt(CStreamBase *self, int a, int cursor, int fade);
int CStreamBase_Play(CStreamBase *self);
int CStreamBase_PlayFadeIn(CStreamBase *self, int fade);
int CStreamBase_FadeOut(CStreamBase *self, int fade);
int CStreamBase_Stop(CStreamBase *self);
int CStreamBase_Pause(CStreamBase *self);
int CStreamBase_Resume(CStreamBase *self);
int CStreamBase_SetVolume(CStreamBase *self, float volume);
int CStreamBase_RestartAt(CStreamBase *self, int cursor);   /* a cursor GetCursor returned */
int CStreamBase_IsReady(CStreamBase *self);
int CStreamBase_IsStopped(CStreamBase *self);
int CStreamBase_IsPlaying(CStreamBase *self);
int CStreamBase_BeginCrossFade(CStreamBase *self, int ch);
void CStreamBase_EndCrossFade(CStreamBase *self);
int CStreamBase_SetCrossFadeChannel(CStreamBase *self, int ch);
int CStreamBase_CrossFadeStart(CStreamBase *self, int a, int fade);
int CStreamBase_CrossFadeAt(CStreamBase *self, int a, int cursor, int fade);
int CStreamBase_CrossFadeFromPosition(CStreamBase *self, int a, int fade);
int CStreamBase_SwapChannelsStart(CStreamBase *self, int a, int fade);
int CStreamBase_SwapChannelsAt(CStreamBase *self, int a, int cursor, int fade);
int CStreamBase_SwapChannels(CStreamBase *self);
int CStreamBase_HasPreloadSize(CStreamBase *self);
void *CStreamBase_QueryEntry(CStreamBase *self, int a);
int CStreamBase_GetLength(CStreamBase *self);       /* milliseconds */
int CStreamBase_GetRemaining(CStreamBase *self);    /* milliseconds */
int CStreamBase_GetCursor(CStreamBase *self);       /* StreamInfo.cursor; -1 when stopped */
int CStreamBase_SetupEntryHeader(CStreamBase *self, int a);
int CStreamBase_GetEntryId(CStreamBase *self, int a);
int CStreamBase_SelectEntry(CStreamBase *self, int a);
int CStreamBase_SetPreloadSize(CStreamBase *self, int size);
int CStreamBase_CursorToDataPosition(CStreamBase *self, int cursor, int stereo);

#endif
