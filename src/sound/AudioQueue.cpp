/* The movie sound queue object file (retail 0x08cb30 to 0x08d0a4): a ring of PCM buffers the
   movie decoder fills and an output thread plays on audio channel 1, guarded by a semaphore.
   The ring's counters live in globals so the thread and the decoder share them. */

#include "psp/kernel.h"

extern "C" {
SceUID sceKernelCreateSema(const char *name, unsigned int attr, int init, int max, void *opt);
int sceKernelDeleteSema(SceUID sema);
int sceKernelWaitSema(SceUID sema, int count, unsigned int *timeout);
int sceKernelSignalSema(SceUID sema, int count);
int sceKernelDelayThread(unsigned int usec);
int sceKernelExitThread(int status);
}

int AudioSetDataLength(int channel, int samples);
int AudioOutputPannedBlocking(int channel, int left, int right, void *buf);
void *MovieVplAlloc(void *heap, int size) __asm__("_ZN9CMovieVpl5AllocEi");
void *MovieVplAllocAligned(void *heap, int align, int size) __asm__("_ZN9CMovieVpl12AllocAlignedEii");
extern void *g_movieVpl;

extern int g_movieAudioQuit;
extern int g_movieAudioWrite;
extern int g_movieAudioRead;
extern int g_movieAudioFilled;
extern int g_movieAudioCount;
extern int g_soundBuffersPlayed;
extern int g_soundStalls;

/* The queue's data; the sound thread works on a copy of it. */
struct SAudioQueue {
    SceUID sema;
    int *quit;
    void **bufs;
    int *write;
    int *read;
    int *filled;
    int *count;
    SceUID start; /* signalled when the movie starts playing */
};

class CAudioQueue : public SAudioQueue {
public:
    CAudioQueue(int size, int count, int arg);
    ~CAudioQueue();
    int Reset();
    int Front(void **out);
    int Push();
    int PlayNext();
};

/* @implements 0x08cb30 us _ZN11CAudioQueueC2Eiii
   WHAT IT DOES: Constructs the queue: reserves the audio channel, creates the lock semaphore,
   allocates count buffers of size bytes and points the counters at the shared globals. */
/* @implements 0x08cc44 us _ZN11CAudioQueueC1Eiii
   WHAT IT DOES: The same constructor (complete object version). */
CAudioQueue::CAudioQueue(int size, int n, int arg)
{
    AudioSetDataLength(1, 2048);
    sema = sceKernelCreateSema("sound_lock_sema", 0, 1, 1, 0);
    bufs = (void **)MovieVplAlloc(g_movieVpl, n * 4);
    for (int i = 0; i < n; i++) {
        void **slot = (void **)(i * 4 + (int)bufs);
        *slot = MovieVplAllocAligned(g_movieVpl, 64, size);
    }
    quit = &g_movieAudioQuit;
    write = &g_movieAudioWrite;
    read = &g_movieAudioRead;
    filled = &g_movieAudioFilled;
    count = &g_movieAudioCount;
    start = arg;
    g_movieAudioCount = n;
}

/* @implements 0x08cd58 us _ZN11CAudioQueueD2Ev
   WHAT IT DOES: Destroys the lock semaphore. */
/* @implements 0x08cd74 us _ZN11CAudioQueueD1Ev
   WHAT IT DOES: The same destructor (complete object version). */
CAudioQueue::~CAudioQueue()
{
    sceKernelDeleteSema(sema);
}

/* @implements 0x08cd90 us _ZN11CAudioQueue5ResetEv
   WHAT IT DOES: Empties the queue and clears the play and stall counters. Returns 0. */
int CAudioQueue::Reset()
{
    g_soundBuffersPlayed = 0;
    g_soundStalls = 0;
    *quit = 0;
    *write = 0;
    *read = 0;
    *filled = 0;
    return 0;
}

/* @implements 0x08cdc8 us _ZN11CAudioQueue5FrontEPPv
   WHAT IT DOES: Returns how many buffers are free and gives the next one to fill (none when
   the queue is full). */
int CAudioQueue::Front(void **out)
{
    int n = *count - *filled;
    if (n > 0)
        *out = bufs[*write];
    else
        *out = 0;
    return n;
}

/* @implements 0x08ce0c us _ZN11CAudioQueue4PushEv
   WHAT IT DOES: Queues the buffer just filled (under the lock) and moves the fill position
   on. Returns 0. */
int CAudioQueue::Push()
{
    sceKernelWaitSema(sema, 1, 0);
    (*filled)++;
    sceKernelSignalSema(sema, 1);
    *write = (*write + 1) % *count;
    return 0;
}

/* @implements 0x08ce84 us _ZN11CAudioQueue8PlayNextEv
   WHAT IT DOES: Plays the next queued buffer at full volume on channel 1 and moves the play
   position on. Returns 0. */
int CAudioQueue::PlayNext()
{
    AudioOutputPannedBlocking(1, 0x8000, 0x8000, bufs[*read]);
    *read = (*read + 1) % *count;
    return 0;
}

/* @implements 0x08cef8 us _Z16MovieSoundThreadjPv
   WHAT IT DOES: The sound thread. Works on a copy of the queue: waits for the start signal,
   then until the quit flag is set plays each queued buffer and (from the second one on)
   releases the buffer played before it, or sleeps a millisecond and counts a stall when
   nothing is queued. On quit it plays what is left, releasing each, sends a silent buffer
   to channel 1 and ends the thread. */
int MovieSoundThread(SceSize args, void *argp)
{
    CAudioQueue *p = (CAudioQueue *)argp;
    SAudioQueue q = *p;
    int n = 0;

    sceKernelWaitSema(q.start, 1, 0);
    while (*p->quit == 0) {
        if (*p->filled > 0) {
            p->PlayNext();
            if (n > 0) {
                sceKernelWaitSema(q.sema, 1, 0);
                (*q.filled)--;
                sceKernelSignalSema(q.sema, 1);
            } else
                n++;
            g_soundBuffersPlayed++;
        } else {
            g_soundStalls++;
            sceKernelDelayThread(1000);
        }
    }
    while (*p->filled > 0) {
        p->PlayNext();
        sceKernelWaitSema(q.sema, 1, 0);
        (*q.filled)--;
        sceKernelSignalSema(q.sema, 1);
        g_soundBuffersPlayed++;
    }
    AudioOutputPannedBlocking(1, 0x8000, 0x8000, 0);
    sceKernelExitThread(0);
    return 0;
}
