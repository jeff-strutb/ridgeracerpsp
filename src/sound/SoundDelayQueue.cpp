/* The delayed sound start queue (retail 0x10e788 to 0x10ed74): up to 64 pending sound
   requests, each started through the voice code (0x1104ec) when its delay runs out, plus the
   immediate start path that copies a request, reads the tone's delay and starts it while
   fewer than 16 starts are in progress. One global queue (g_delayQueue) is reached through
   g_openDelayQueue while it is open. Error 0x80000000 means the queue is closed, already open or the
   request is invalid. */

/* A sound request (36 bytes). */
struct SoundReq {
    int state;              /* -1 free, 0 pending */
    unsigned short idx;
    unsigned short bank;
    int key;
    int entryWord10;
    float vol;
    short pan;
    short pad22;
    int delay;              /* ticks left */
    short pitch;
    short pad30;
    int flagBit2;
};

/* A queued request and the key it was queued under. */
struct SoundQEntry {
    SoundReq r;
    int qkey;
};

/* The voice a request is started on. */
struct SoundVoice {
    int id;                 /* -1 or 255 when none */
    int kind;               /* 0 any, 2 or 3 by the start's flag */
    int delay;
};

/* What the voice code reports about a sound. */
struct SoundInfo {
    int id;
    int kind;
    int toneDelay;
};

extern "C" {
int StartRequestedTone(unsigned short bank, unsigned short idx, SoundReq *r);
int ReadToneDelay(unsigned short bank, unsigned short idx, SoundReq *r);
int ReadToneLink(unsigned short bank, unsigned short idx, SoundInfo *info);
extern int g_linkedStartsInProgress; /* starts in progress */
}

class CSoundDelayQueue {
public:
    SoundQEntry e[64];
    int count;

    CSoundDelayQueue();
    ~CSoundDelayQueue() {}
    int OpenQueue(int n);
    int CloseQueue();
    int StepQueue(int dt);
    int DropRequests(SoundReq *r);
    int DropAllRequests();
    int CountRequests(int key);
    int AddRequest(SoundReq *r);
    int UpdateRequest(SoundReq *r);
};

CSoundDelayQueue *g_openDelayQueue;
CSoundDelayQueue g_delayQueue;

extern "C" {
/* @implements 0x10e788 us DelayQueueNothing
   WHAT IT DOES: Does nothing and returns 0. */
int DelayQueueNothing(void)
{
    return 0;
}
}

/* @implements 0x10e790 us _ZN16CSoundDelayQueueC2Ev
   WHAT IT DOES: Constructs the queue closed (no entries). */
/* @implements 0x10e79c us _ZN16CSoundDelayQueueC1Ev
   WHAT IT DOES: The complete-object form of the same constructor. */
CSoundDelayQueue::CSoundDelayQueue()
{
    count = -1;
}

/* @implements 0x10e7a8 us _ZN16CSoundDelayQueue9OpenQueueEi
   WHAT IT DOES: Opens the queue with n free entries. */
int CSoundDelayQueue::OpenQueue(int n)
{
    int i;

    for (i = 0; i < n; i++)
        e[i].r.state = -1;
    count = n;
    return 0;
}

/* @implements 0x10e7d8 us _ZN16CSoundDelayQueue10CloseQueueEv
   WHAT IT DOES: Closes the queue. */
int CSoundDelayQueue::CloseQueue()
{
    count = -1;
    return 0;
}

/* @implements 0x10e7e8 us _ZN16CSoundDelayQueue9StepQueueEi
   WHAT IT DOES: Counts every pending request down by dt ticks; one whose delay runs out is
   started (0x1104ec) with its queue key and freed. */
int CSoundDelayQueue::StepQueue(int dt)
{
    int i;

    for (i = 0; i < count; i++) {
        SoundQEntry *q = &e[i];
        if (q->r.state == -1)
            continue;
        int t = q->r.delay - dt;
        if (t > 0) {
            q->r.delay = t;
        } else {
            q->r.delay = 0;
            q->r.key = q->qkey;
            StartRequestedTone(q->r.bank, q->r.idx, &q->r);
            q->r.state = -1;
        }
    }
    return 0;
}

/* @implements 0x10e898 us _ZN16CSoundDelayQueue12DropRequestsEP8SoundReq
   WHAT IT DOES: Drops every pending request with r's key. */
int CSoundDelayQueue::DropRequests(SoundReq *r)
{
    int i;

    for (i = 0; i < count; i++)
        if (e[i].r.state != -1 && e[i].r.key == r->key)
            e[i].r.state = -1;
    return 0;
}

/* @implements 0x10e8e4 us _ZN16CSoundDelayQueue15DropAllRequestsEv
   WHAT IT DOES: Drops every request. */
int CSoundDelayQueue::DropAllRequests()
{
    int i;

    for (i = 0; i < count; i++)
        e[i].r.state = -1;
    return 0;
}

/* @implements 0x10e918 us _ZN16CSoundDelayQueue13CountRequestsEi
   WHAT IT DOES: Returns how many pending requests have the key. */
int CSoundDelayQueue::CountRequests(int key)
{
    int i;
    int n = 0;

    for (i = 0; i < count; i++)
        if (e[i].r.state != -1)
            n += e[i].r.key == key;
    return n;
}

/* @implements 0x10e958 us _ZN16CSoundDelayQueue10AddRequestEP8SoundReq
   WHAT IT DOES: Queues a copy of r in the first free entry, pending, under r's key; returns
   -1 when the queue is full. */
int CSoundDelayQueue::AddRequest(SoundReq *r)
{
    int i;

    for (i = 0; i < count; i++) {
        if (e[i].r.state == -1) {
            e[i].r = *r;
            e[i].r.state = 0;
            e[i].qkey = r->key;
            return 0;
        }
    }
    return -1;
}

/* @implements 0x10e9e8 us _ZN16CSoundDelayQueue13UpdateRequestEP8SoundReq
   WHAT IT DOES: Updates the first pending request queued under r's key with r's volume and
   the two settings at +20 and +28. */
int CSoundDelayQueue::UpdateRequest(SoundReq *r)
{
    int i;

    for (i = 0; i < count; i++) {
        if (e[i].r.state == 0 && e[i].qkey == r->key) {
            e[i].r.vol = r->vol;
            e[i].r.pan = r->pan;
            e[i].r.pitch = r->pitch;
            break;
        }
    }
    return 0;
}

extern "C" {
/* @implements 0x10ea3c us OpenDelayQueue
   WHAT IT DOES: Opens the global queue with n entries; 0x80000000 if it is already open. */
int OpenDelayQueue(int n)
{
    if (g_openDelayQueue)
        return 0x80000000;
    g_openDelayQueue = &g_delayQueue;
    g_delayQueue.OpenQueue(n);
    return 0;
}

/* @implements 0x10ea80 us CloseDelayQueue
   WHAT IT DOES: Closes the global queue; 0x80000000 if it is not open. */
int CloseDelayQueue(void)
{
    if (!g_openDelayQueue)
        return 0x80000000;
    int r = g_openDelayQueue->CloseQueue();
    g_openDelayQueue = 0;
    return r;
}

/* @implements 0x10eac8 us StepDelayQueue
   WHAT IT DOES: Advances the global queue by dt ticks. */
int StepDelayQueue(int dt)
{
    return g_openDelayQueue->StepQueue(dt);
}

/* @implements 0x10eaec us QueueDelayedSound
   WHAT IT DOES: Queues a delayed request on the global queue; 0x80000000 if it has no
   delay. */
int QueueDelayedSound(SoundReq *r)
{
    if (!r->delay)
        return 0x80000000;
    return g_openDelayQueue->AddRequest(r);
}

/* @implements 0x10eb28 us StartLinkedSound
   WHAT IT DOES: Starts request q on a voice now: rejects a missing voice or one of the
   wrong kind for the flag, builds a copy of the request for that voice, takes the sound's
   tone's own delay off its delay and starts it (0x1104ec) while fewer than 16 starts are in progress,
   keeping the start's setting at +12. Returns the start's result or 0x80000000. */
int StartLinkedSound(SoundReq *q, SoundVoice *v, int flag)
{
    int ret = 0x80000000;
    SoundReq r;
    SoundInfo info;

    if (v->id != -1 && v->id != 255) {
        if (v->kind == 0 || v->kind == (flag ? 2 : 3)) {
            r.bank = q->bank;
            r.idx = v->id;
            r.vol = q->vol;
            r.pan = q->pan;
            r.pitch = q->pitch;
            r.entryWord10 = q->entryWord10;
            r.key = q->key;
            r.delay = v->delay;
            ReadToneDelay(q->bank, v->id, &r);
            ReadToneLink(q->bank, q->idx, &info);
            r.delay -= info.toneDelay;
            g_linkedStartsInProgress++;
            if (g_linkedStartsInProgress < 16) {
                ret = StartRequestedTone(q->bank, v->id, &r);
                q->entryWord10 = r.entryWord10;
            }
            g_linkedStartsInProgress--;
        }
    }
    return ret;
}

/* @implements 0x10ec60 us UpdateDelayedSound
   WHAT IT DOES: Updates a pending request on the global queue (0x10e9e8). */
int UpdateDelayedSound(SoundReq *r)
{
    return g_openDelayQueue->UpdateRequest(r);
}

/* @implements 0x10ec84 us DropDelayedSounds
   WHAT IT DOES: Drops the global queue's requests with r's key. */
int DropDelayedSounds(SoundReq *r)
{
    return g_openDelayQueue->DropRequests(r);
}

/* @implements 0x10eca8 us DropAllDelayedSounds
   WHAT IT DOES: Drops every request on the global queue. */
int DropAllDelayedSounds(void)
{
    return g_openDelayQueue->DropAllRequests();
}

/* @implements 0x10ecc8 us CountDelayedSounds
   WHAT IT DOES: Returns how many requests on the global queue share r's key. */
int CountDelayedSounds(SoundReq *r)
{
    return g_openDelayQueue->CountRequests(r->key);
}
}

/* @implements 0x10ecf0 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the global queue at start up. */
/* @implements 0x10ed34 us _GLOBAL__I
   WHAT IT DOES: The start up entry for this file's static data. */
/* @implements 0x10ed54 us _GLOBAL__D
   WHAT IT DOES: The shutdown entry for this file's static data. */
