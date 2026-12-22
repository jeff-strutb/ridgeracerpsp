/* SoundDelayQueue.h: tones that start later (src/sound/SoundDelayQueue.cpp). */
#ifndef RR_SOUND_SOUNDDELAYQUEUE_H
#define RR_SOUND_SOUNDDELAYQUEUE_H

#include "sound/NuSound.h"

typedef struct SoundQEntry {
    SoundReq r;                 /* r.ch: -1 the entry is free, 0 it waits */
    int32_t  qkey;              /* the key it was queued under */
} SoundQEntry;
RR_SIZE32(SoundQEntry, 0x28);

typedef struct CSoundDelayQueue {
    SoundQEntry e[64];
    int32_t     count;          /* -1: closed */
} CSoundDelayQueue;
RR_SIZE32(CSoundDelayQueue, 0xa04);

extern CSoundDelayQueue *g_openDelayQueue;
extern CSoundDelayQueue g_delayQueue;
extern int32_t g_linkedStartsInProgress;

void CSoundDelayQueue_Init(CSoundDelayQueue *self);
int CSoundDelayQueue_OpenQueue(CSoundDelayQueue *self, int n);
int CSoundDelayQueue_CloseQueue(CSoundDelayQueue *self);
int CSoundDelayQueue_StepQueue(CSoundDelayQueue *self, int dt);
int CSoundDelayQueue_DropRequests(CSoundDelayQueue *self, SoundReq *r);
int CSoundDelayQueue_DropAllRequests(CSoundDelayQueue *self);
int CSoundDelayQueue_CountRequests(CSoundDelayQueue *self, int key);
int CSoundDelayQueue_AddRequest(CSoundDelayQueue *self, SoundReq *r);
int CSoundDelayQueue_UpdateRequest(CSoundDelayQueue *self, SoundReq *r);

int DelayQueueNothing(void);
int OpenDelayQueue(int n);
int CloseDelayQueue(void);
int StepDelayQueue(int dt);
int QueueDelayedSound(SoundReq *r);
int StartLinkedSound(SoundReq *q, SoundVoice *v, int flag);
int UpdateDelayedSound(SoundReq *r);
int DropDelayedSounds(SoundReq *r);
int DropAllDelayedSounds(void);
int CountDelayedSounds(SoundReq *r);

#endif
