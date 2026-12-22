/* The delayed sound start queue: up to 64 waiting sound requests, each started when its delay runs
   out, and the immediate start of a tone linked to another, which copies the request, reads the
   tone's delay and starts it while fewer than 16 starts are in progress. One global queue
   (g_delayQueue) is reached through g_openDelayQueue while it is open. NUSOUND_ERROR means the
   queue is closed, already open or the request is invalid. */
#include "sound/SasVoice.h"
#include "sound/SoundDelayQueue.h"

CSoundDelayQueue *g_openDelayQueue;
CSoundDelayQueue g_delayQueue = { .count = -1 };
int32_t g_linkedStartsInProgress;       /* starts in progress */

/* @from 0x10e788
   Does nothing and returns 0. */
int DelayQueueNothing(void)
{
    return 0;
}

/* @from 0x10e790 0x10e79c
   Constructs the queue closed (no entries). */
void CSoundDelayQueue_Init(CSoundDelayQueue *self)
{
    self->count = -1;
}

/* @from 0x10e7a8
   Opens the queue with n free entries. */
int CSoundDelayQueue_OpenQueue(CSoundDelayQueue *self, int n)
{
    int i;

    for (i = 0; i < n; i++)
        self->e[i].r.ch = -1;
    self->count = n;
    return 0;
}

/* @from 0x10e7d8
   Closes the queue. */
int CSoundDelayQueue_CloseQueue(CSoundDelayQueue *self)
{
    self->count = -1;
    return 0;
}

/* @from 0x10e7e8
   Counts every pending request down by dt ticks; one whose delay runs out is
   started with its queue key and freed. */
int CSoundDelayQueue_StepQueue(CSoundDelayQueue *self, int dt)
{
    int i;

    for (i = 0; i < self->count; i++) {
        SoundQEntry *q = &self->e[i];
        if (q->r.ch == -1)
            continue;
        int t = q->r.delay - dt;
        if (t > 0) {
            q->r.delay = t;
        } else {
            q->r.delay = 0;
            q->r.key = q->qkey;
            StartRequestedTone(q->r.bank, q->r.idx, &q->r);
            q->r.ch = -1;
        }
    }
    return 0;
}

/* @from 0x10e898
   Drops every pending request with r's key. */
int CSoundDelayQueue_DropRequests(CSoundDelayQueue *self, SoundReq *r)
{
    int i;

    for (i = 0; i < self->count; i++)
        if (self->e[i].r.ch != -1 && self->e[i].r.key == r->key)
            self->e[i].r.ch = -1;
    return 0;
}

/* @from 0x10e8e4
   Drops every request. */
int CSoundDelayQueue_DropAllRequests(CSoundDelayQueue *self)
{
    int i;

    for (i = 0; i < self->count; i++)
        self->e[i].r.ch = -1;
    return 0;
}

/* @from 0x10e918
   Returns how many pending requests have the key. */
int CSoundDelayQueue_CountRequests(CSoundDelayQueue *self, int key)
{
    int i;
    int n = 0;

    for (i = 0; i < self->count; i++)
        if (self->e[i].r.ch != -1)
            n += self->e[i].r.key == key;
    return n;
}

/* @from 0x10e958
   Queues a copy of r in the first free entry, pending, under r's key; returns
   -1 when the queue is full. */
int CSoundDelayQueue_AddRequest(CSoundDelayQueue *self, SoundReq *r)
{
    int i;

    for (i = 0; i < self->count; i++) {
        if (self->e[i].r.ch == -1) {
            self->e[i].r = *r;
            self->e[i].r.ch = 0;
            self->e[i].qkey = r->key;
            return 0;
        }
    }
    return -1;
}

/* @from 0x10e9e8
   Updates the first pending request queued under r's key with r's volume and
   its pan and pitch. */
int CSoundDelayQueue_UpdateRequest(CSoundDelayQueue *self, SoundReq *r)
{
    int i;

    for (i = 0; i < self->count; i++) {
        if (self->e[i].r.ch == 0 && self->e[i].qkey == r->key) {
            self->e[i].r.vol = r->vol;
            self->e[i].r.pan = r->pan;
            self->e[i].r.pitch = r->pitch;
            break;
        }
    }
    return 0;
}

/* @from 0x10ea3c
   Opens the global queue with n entries; NUSOUND_ERROR if it is already open. */
int OpenDelayQueue(int n)
{
    if (g_openDelayQueue)
        return NUSOUND_ERROR;
    g_openDelayQueue = &g_delayQueue;
    CSoundDelayQueue_OpenQueue(&g_delayQueue, n);
    return 0;
}

/* @from 0x10ea80
   Closes the global queue; NUSOUND_ERROR if it is not open. */
int CloseDelayQueue(void)
{
    if (!g_openDelayQueue)
        return NUSOUND_ERROR;
    int r = CSoundDelayQueue_CloseQueue(g_openDelayQueue);
    g_openDelayQueue = NULL;
    return r;
}

/* @from 0x10eac8
   Advances the global queue by dt ticks. */
int StepDelayQueue(int dt)
{
    return CSoundDelayQueue_StepQueue(g_openDelayQueue, dt);
}

/* @from 0x10eaec
   Queues a delayed request on the global queue; NUSOUND_ERROR if it has no
   delay. */
int QueueDelayedSound(SoundReq *r)
{
    if (!r->delay)
        return NUSOUND_ERROR;
    return CSoundDelayQueue_AddRequest(g_openDelayQueue, r);
}

/* @from 0x10eb28
   Starts request q on a voice now: rejects a missing voice or one of the
   wrong kind for the flag, builds a copy of the request for that voice, takes the sound's
   tone's own delay off its delay and starts it while fewer than 16 starts are in progress,
   handing the linked tone's word10 back in q. Returns the start's result or NUSOUND_ERROR. */
int StartLinkedSound(SoundReq *q, SoundVoice *v, int flag)
{
    int ret = NUSOUND_ERROR;
    SoundReq r = { 0 };
    SoundVoice info;

    if (v->id != -1 && v->id != 255) {
        if (v->kind == 0 || v->kind == (flag ? 2 : 3)) {
            r.bank = q->bank;
            r.idx = (uint16_t)v->id;
            r.vol = q->vol;
            r.pan = q->pan;
            r.pitch = q->pitch;
            r.entryWord10 = q->entryWord10;
            r.key = q->key;
            r.delay = v->delay;
            ReadToneDelay(q->bank, (uint16_t)v->id, &r);
            ReadToneLink(q->bank, q->idx, &info);
            r.delay -= info.delay;
            g_linkedStartsInProgress++;
            if (g_linkedStartsInProgress < 16) {
                ret = StartRequestedTone(q->bank, (uint16_t)v->id, &r);
                q->entryWord10 = r.entryWord10;
            }
            g_linkedStartsInProgress--;
        }
    }
    return ret;
}

/* @from 0x10ec60
   Updates a pending request on the global queue. */
int UpdateDelayedSound(SoundReq *r)
{
    return CSoundDelayQueue_UpdateRequest(g_openDelayQueue, r);
}

/* @from 0x10ec84
   Drops the global queue's requests with r's key. */
int DropDelayedSounds(SoundReq *r)
{
    return CSoundDelayQueue_DropRequests(g_openDelayQueue, r);
}

/* @from 0x10eca8
   Drops every request on the global queue. */
int DropAllDelayedSounds(void)
{
    return CSoundDelayQueue_DropAllRequests(g_openDelayQueue);
}

/* @from 0x10ecc8
   Returns how many requests on the global queue share r's key. */
int CountDelayedSounds(SoundReq *r)
{
    return CSoundDelayQueue_CountRequests(g_openDelayQueue, r->key);
}

/* @from 0x10ecf0 0x10ed34 0x10ed54
   Constructs the global queue at start up. */
