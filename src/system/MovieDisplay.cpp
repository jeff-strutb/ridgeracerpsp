/* The movie display object file (retail 0x08c3e4 to 0x08cb30): a ring of decoded frame
   buffers that the movie thread fills and the display thread shows once per vertical
   blank. The ring's counters live in globals so both threads share them; three semaphores
   start the display, lock the counters and pace the decoder. */

#include "psp/kernel.h"

void BeginCallList();
void EndCallList();

extern "C" {
SceUID sceKernelCreateSema(const char *name, unsigned int attr, int init, int max, void *opt);
int sceKernelDeleteSema(SceUID sema);
int sceKernelWaitSema(SceUID sema, int count, unsigned int *timeout);
int sceKernelSignalSema(SceUID sema, int count);
int sceKernelPollSema(SceUID sema, int count);
int sceKernelExitThread(int status);
int sceDisplayWaitVblankStart(void);
void *malloc(unsigned int size);
void free(void *p);
}

void *memalign(unsigned int align, unsigned int size) __asm__("memalign");
void SwitchPixelFormat(int psm, unsigned int fill);
void CopyImageToDrawBuffer(int psm, int sx, int sy, int height, int width, int srcw, void *src, int dx, int dy);

extern int g_movieDisplayQuit;
extern int g_movieDisplayWrite;
extern int g_movieDisplayRead;
extern int g_movieDisplayFilled;
extern int g_movieDisplayCount;
extern int g_movieVblankCount;
extern int g_movieFrameCounter;
extern int g_movieFrameToggle;

/* The display object's data; the display thread works on a copy of it. */
struct SMovieDisplay {
    SceUID start;
    SceUID lock;
    SceUID wait;
    int *quit;
    void **bufs;
    int *write;
    int *read;
    int *filled;
    int *count;
    SceUID sync;
    int busy;
};

class CMovieDisplay : public SMovieDisplay {
public:
    CMovieDisplay(int size, int n, SceUID sync);
    ~CMovieDisplay();
    int Reset();
    int Front(void **out);
    int Push();
    int Show();
};

/* @implements 0x08c3e4 us _ZN13CMovieDisplayC2Eiii
   WHAT IT DOES: Clears the screen, creates the start, lock and display wait semaphores,
   allocates n frame buffers of size bytes (16 byte aligned) and points the counters at the
   shared globals. */
/* @implements 0x08c528 us _ZN13CMovieDisplayC1Eiii
   WHAT IT DOES: The same constructor (complete object version). */
CMovieDisplay::CMovieDisplay(int size, int n, SceUID s)
{
    SwitchPixelFormat(3, 0);
    start = sceKernelCreateSema("start_sema", 0, 0, 1, 0);
    lock = sceKernelCreateSema("lock_sema", 0, 1, 1, 0);
    wait = sceKernelCreateSema("display_wait_sema", 0, 0, 1, 0);
    bufs = (void **)malloc(n * 4);
    for (int i = 0; i < n; i++) {
        void **slot = (void **)(i * 4 + (int)bufs);
        *slot = memalign(16, size);
    }
    sync = s;
    g_movieDisplayCount = n;
    quit = &g_movieDisplayQuit;
    write = &g_movieDisplayWrite;
    read = &g_movieDisplayRead;
    filled = &g_movieDisplayFilled;
    count = &g_movieDisplayCount;
    busy = 0;
}

/* @implements 0x08c66c us _ZN13CMovieDisplayD2Ev
   WHAT IT DOES: Frees the frame buffers and deletes the semaphores. */
/* @implements 0x08c70c us _ZN13CMovieDisplayD1Ev
   WHAT IT DOES: The same destructor (complete object version). */
CMovieDisplay::~CMovieDisplay()
{
    if (bufs) {
        for (int i = 0; i < *count; i++) {
            if (bufs[i])
                free(bufs[i]);
        }
        free(bufs);
    }
    sceKernelDeleteSema(start);
    sceKernelDeleteSema(lock);
    sceKernelDeleteSema(wait);
}

/* @implements 0x08c7ac us _ZN13CMovieDisplay5ResetEv
   WHAT IT DOES: Empties the ring and the frame counters and takes back any pending signal of
   the start, display wait and sync semaphores. Returns 0. */
int CMovieDisplay::Reset()
{
    g_movieVblankCount = 0;
    g_movieFrameCounter = 0;
    *quit = 0;
    *write = 0;
    *read = 0;
    *filled = 0;
    sceKernelPollSema(start, 1);
    sceKernelPollSema(wait, 1);
    sceKernelPollSema(sync, 1);
    return 0;
}

/* @implements 0x08c824 us _ZN13CMovieDisplay5FrontEPPv
   WHAT IT DOES: Returns the number of free buffers; when there is one, *out is the next
   buffer to decode into, else 0. */
int CMovieDisplay::Front(void **out)
{
    int n = *count - *filled;
    if (n > 0)
        *out = bufs[*write];
    else
        *out = 0;
    return n;
}

/* @implements 0x08c868 us _ZN13CMovieDisplay4PushEv
   WHAT IT DOES: Queues the decoded buffer: one more filled, the write index advanced round
   the ring, under the lock. Returns 0. */
int CMovieDisplay::Push()
{
    sceKernelWaitSema(lock, 1, 0);
    (*filled)++;
    *write = (*write + 1) % *count;
    sceKernelSignalSema(lock, 1);
    return 0;
}

/* @implements 0x08c8e0 us _ZN13CMovieDisplay4ShowEv
   WHAT IT DOES: Copies the next frame buffer to the screen. Every second call it releases
   the buffer (one fewer filled, never below 0) and signals the display wait semaphore.
   Returns 0. */
int CMovieDisplay::Show()
{
    void *buf = bufs[(*write + 1) % *count];
    BeginCallList();
    CopyImageToDrawBuffer(3, 0, 0, 272, 480, 512, buf, 0, 0);
    EndCallList();
    g_movieFrameToggle = !g_movieFrameToggle;
    if (g_movieFrameToggle) {
        sceKernelWaitSema(lock, 1, 0);
        if (--*filled < 0)
            *filled = 0;
        sceKernelSignalSema(lock, 1);
        sceKernelSignalSema(wait, 1);
    }
    return 0;
}

/* @implements 0x08c9d4 us MovieDisplayThread
   WHAT IT DOES: The display thread. It gets a copy of the display object, waits for the
   start signal, signals the sync semaphore once and waits vertical blanks (counting them)
   until the quit flag is set, then signals again and counts down the filled buffers once
   per lock until fewer than two remain, and exits. */
int MovieDisplayThread(SceSize args, void *argp)
{
    SMovieDisplay *p = (SMovieDisplay *)argp;
    SMovieDisplay d = *p;
    int first = 1;

    sceKernelWaitSema(d.start, 1, 0);
    while (*p->quit == 0) {
        if (first) {
            sceKernelSignalSema(d.sync, 1);
            first = 0;
        }
        sceDisplayWaitVblankStart();
        g_movieVblankCount++;
    }
    sceKernelSignalSema(d.sync, 1);
    while (*p->filled >= 2) {
        sceKernelWaitSema(d.lock, 1, 0);
        (*d.filled)--;
        sceKernelSignalSema(d.lock, 1);
        g_movieVblankCount++;
    }
    sceKernelExitThread(0);
    return 0;
}
