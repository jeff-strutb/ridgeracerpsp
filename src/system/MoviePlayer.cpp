/* The movie player object file (retail 0x08a3c0 to 0x08c3e4): plays a PMF movie through
   sceMpeg with a display, a read, a movie and (for movies with sound) a sound thread. One
   player exists at a time (g_moviePlayer); the state globals tell the game whether a movie is
   starting, playing or finished. The introduction movies carry hard subtitles, a timing
   table read from the MovieHardSub package and drawn over the movie. The object file ends
   with a small two-ended buffer allocator and the "movie" variable-length memory pool the
   decoder buffers come from. */

#include "psp/kernel.h"

int GetLanguage();
void BeginCallList();
void EndCallList();

extern "C" {
int strcmp(const char *, const char *);
int iprintf(const char *, ...);
void *malloc(unsigned int size);
void free(void *p);
void *memalign(unsigned int align, unsigned int size);
void DebugPrint(void *buf, int size, int x, int y, int color, const char *fmt, ...);
int CountTextLines(void *layer, int id, int a);
int MovieDisplayThread(SceSize args, void *argp);
int MovieReadThread(SceSize args, void *argp);
int MovieSoundThread(SceSize args, void *argp);
SceUID sceKernelCreateVpl(const char *name, int part, unsigned int attr, unsigned int size, void *opt);
int sceKernelDeleteVpl(SceUID uid);
int sceKernelAllocateVpl(SceUID uid, unsigned int size, void **data, unsigned int *timeout);
SceUID sceKernelCreateSema(const char *name, unsigned int attr, int init, int max, void *opt);
int sceKernelDeleteSema(SceUID sema);
int sceKernelWaitSema(SceUID sema, int count, unsigned int *timeout);
int sceKernelSignalSema(SceUID sema, int count);
SceUID sceKernelCreateThread(const char *name, int (*entry)(SceSize, void *), int prio, int stack, unsigned int attr, void *opt);
int sceKernelStartThread(SceUID thid, SceSize arglen, void *argp);
int sceKernelWaitThreadEnd(SceUID thid, unsigned int *timeout);
int sceKernelTerminateDeleteThread(SceUID thid);
SceUID sceKernelGetThreadId(void);
int sceKernelGetThreadCurrentPriority(void);
int sceMpegInit(void);
int sceMpegFinish(void);
int sceMpegRingbufferQueryMemSize(int packets);
int sceMpegRingbufferConstruct(void *ring, int packets, void *data, int size, int (*cb)(void *, int, void *), void *param);
void sceMpegRingbufferDestruct(void *ring);
int sceMpegRingbufferAvailableSize(void *ring);
int sceMpegQueryMemSize(int mode);
int sceMpegCreate(void *mpeg, void *data, int size, void *ring, int width, int mode, int ddrtop);
void sceMpegDelete(void *mpeg);
int sceMpegQueryStreamOffset(void *mpeg, void *buf, unsigned int *offset);
int sceMpegQueryStreamSize(void *buf, int *size);
void *sceMpegRegistStream(void *mpeg, int type, int num);
int sceMpegUnRegistStream(void *mpeg, void *stream);
void *sceMpegMallocAvcEsBuf(void *mpeg);
void sceMpegFreeAvcEsBuf(void *mpeg, void *buf);
int sceMpegQueryAtracEsSize(void *mpeg, int *es, int *out);
int sceMpegInitAu(void *mpeg, void *buf, void *au);
int sceMpegGetAvcAu(void *mpeg, void *stream, void *au, int *attr);
int sceMpegGetAtracAu(void *mpeg, void *stream, void *au, void *attr);
int sceMpegFlushAllStream(void *mpeg);
int sceMpegAvcDecode(void *mpeg, void *au, int width, void *buf, int *n);
int sceMpegAvcDecodeStop(void *mpeg, int width, void *buf, int *n);
int sceMpegAtracDecode(void *mpeg, void *au, void *buf, int init);
}

void SwitchPixelFormat(int psm, unsigned int fill);
void DrawTextScaled(void *layer, int x, int y, float sx, float sy, float r, float g, float b, float a, int id, int w)
    __asm__("_ZN10CMenuLayer14DrawTextScaledEiiiiffffff");

extern char g_debugText[];
extern void *g_movieTextLayer;

/* Movie state shared with the game. */
extern int g_movieRunStatus;   /* 1 while playing; the game writes -10 to stop the movie */
extern int g_movieDataReady;   /* 0 while a short stream read is being retried */
extern int g_movieHasEnded;
extern int g_movieHasSound;   /* the movie has sound */
extern int g_movieShowSubtitles;   /* draw the subtitles */
extern void *g_movieDecodeBuffer; /* the frame buffer being decoded into */
extern int g_movieError;   /* setup error: 0, 1 (file) or 5 (decoder) */
extern int g_moviePhase;   /* 0 starting, 1 playing, 2 finished */
extern int g_movieState;   /* 1 while a player exists, -1 just after it ended */
extern int g_movieFramesPlayed;   /* frames played */
extern int g_movieNumber;   /* the movie number */

/* A data package: one archive file from the disc, whose entries are looked up by name. */
class CPackage {
public:
    CPackage() { package = -1; }
    ~CPackage() { Release(); }
    void Allocate(const char *name, void *heap, int fromTop);
    void Release();
    void Load(unsigned char noWait);
    char *FindFile(const char *name);
    int package;
    int pad4[69];
};

/* A character of the subtitle text, kept as the byte it is. */
struct TextByte {
    char c;
};

/* The hard subtitle table. */
class CMovieHardSub {
public:
    CMovieHardSub();
    ~CMovieHardSub();
    int Load();
    void Clear(char *buf, int n);
    int Draw();

    int start[15];
    int end[15];
    int id[15];
    int count;
    int x;
    int y;
    int oneLineY;
    int shadowOffset;
    float scale;
    int shadowMode;
    int fadeFrames;
    float alpha;
    float alphaStep;
};

/* The movie stream file (its own object file). */
class CMovieFile {
public:
    int MovieFileOpenStub(const char *name, int mode);
    int Open(const char *name, int mode) __asm__("_ZN10CMovieFile4OpenEPKc");
    int Close();
    int Read(void *buf, int size);
    long long Seek(long long offset, int whence);

    int fd;
};

/* The display ring (MovieDisplay.cpp). */
class CMovieDisplay {
public:
    CMovieDisplay(int size, int n, SceUID sync);
    ~CMovieDisplay();
    int Reset();
    int Front(void **out);
    int Push();
    int Show();
    int Space() { return *count - *filled; }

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

/* The stream feeder (MpegFeeder.cpp). */
class CMpegFeeder {
public:
    CMpegFeeder(void *ring);
    ~CMpegFeeder();
    int Reset(int s);
    /* Waits for the feeder while the stream is not all read and the ring buffer has room. */
    void WaitForPackets()
    {
        if (*state != 1 && sceMpegRingbufferAvailableSize(ring) != 0)
            sceKernelWaitSema(sema, 1, 0);
    }

    int streamSize;
    SceUID sema;
    void *ring;
    int *state;
};

/* The sound queue (AudioQueue.cpp). */
class CAudioQueue {
public:
    CAudioQueue(int size, int count, int arg);
    ~CAudioQueue();
    int Reset();
    int Front(void **out);
    int Push();
    int Space() { return *count - *filled; }

    SceUID sema;
    int *quit;
    void **bufs;
    int *write;
    int *read;
    int *filled;
    int *count;
    int pad28;
};

/* A buffer handed out from both ends: low allocations move cur up from start, high ones
   move top down from end. */
class CMovieArena {
public:
    void Init(int size, int base);
    void Free();
    int Get(int size, int high);
    int GetAligned(int align, int size);
    void Reset();

    int size;
    int base;
    int start;
    int end;
    int cur;
    int top;
};

/* The "movie" variable-length memory pool. */
class CMovieVpl {
public:
    CMovieVpl();
    ~CMovieVpl();
    void *Alloc(int size);
    void *AllocAligned(int align, int size);

    SceUID id;
};

/* The streams the movie thread decodes. */
struct MovieStreams {
    void *video;
    void *videoAu;
    void *audio;
    void *audioAu;
};

class CMoviePlayer {
public:
    CMoviePlayer(const char *name, int sound);
    ~CMoviePlayer();
    int Update();
    int Start(const char *name);
    int Ready();
    int FindStream(void *mpeg, CMovieFile *f, int *size);
    int Decode(void *ring, MovieStreams *s);

    int mpeg;
    char ring[44];
    void *video;
    void *audio;
    char videoAu[24];
    char audioAu[24];
    CMovieFile file;
    int pad108[3];
    int ringSize;
    int mpegSize;
    int streamSize;
    int atracSize;
    int atracOut;
    MovieStreams streams;
    void *avcBuf;
    void *ringData;
    void *mpegData;
    void *atracBuf;
    SceUID displayThread;
    SceUID readThread;
    SceUID soundThread;
    SceUID movieThread;
    SceUID syncSema;
    int priority;
    int movie;
    int frames;
};

extern CMovieDisplay *g_movieDisplay;
extern CAudioQueue *g_movieAudioQueue;
extern CMpegFeeder *g_mpegFeeder;
extern CMoviePlayer *g_moviePlayer;
extern CMovieHardSub *g_movieHardSub;
extern CMovieVpl *g_movieVpl;


int ReadMoviePackets(void *data, int packets, void *param);
int MovieDecodeThread(SceSize args, void *argp);

/* @implements 0x08a3c0 us _ZN13CMovieHardSubC2Ev
   WHAT IT DOES: Empties the table and sets the subtitle drawing defaults (position 240, 236,
   width 246, scale 0.8, fade over 10 frames). */
/* @implements 0x08a41c us _ZN13CMovieHardSubC1Ev
   WHAT IT DOES: The same constructor (complete object version). */
CMovieHardSub::CMovieHardSub()
{
    x = 240;
    y = 236;
    oneLineY = 246;
    shadowOffset = 1;
    scale = 0.8f;
    shadowMode = 1;
    fadeFrames = 10;
    alpha = 1.0f;
    count = 0;
    alphaStep = alpha / fadeFrames;
}

/* @implements 0x08a478 us _ZN13CMovieHardSubD2Ev
   WHAT IT DOES: The empty destructor. */
/* @implements 0x08a480 us _ZN13CMovieHardSubD1Ev
   WHAT IT DOES: The same (complete object version). */
CMovieHardSub::~CMovieHardSub()
{
}

/* @implements 0x08a488 us _ZN13CMovieHardSub4LoadEv
   WHAT IT DOES: Opens the MovieHardSub package and parses its Hardsub text: for each "STR"
   line it reads the start, end and id numbers into the next table entry; "END" stores the
   entry count. An unknown word prints an error and returns 1; otherwise returns 0.
   Remaining difference: retail reads the third number's digits with lbu and keeps the byte
   in a register (seb at the compare and at the add, as for the word copy loop); every
   spelling tried gives lb, which shifts the register choice of all three numbers.
   `while ((ch = *p) != '\n')` compiles identically (lb). Retail's `move a1,v1` is a QImode
   register copy, so its char lives in an unpromoted temporary, not a promoted local. */
int CMovieHardSub::Load()
{
    char line[128];
    CPackage pkg;
    char word[64];
    int n = 0;

    pkg.Allocate("MovieHardSub", 0, 0);
    pkg.Load(0);
    char *p = pkg.FindFile("Hardsub");
    if (*p) {
        do {
            int i;
            int a, b, c;
            Clear(word, 64);
            for (i = 0; *p != ' ' && *p != '\n'; i++) {
                word[i] = *p;
                p++;
            }
            p++;
            if (strcmp("END", word) == 0) {
                count = n;
                break;
            }
            if (strcmp("STR", word) != 0) {
                iprintf("ERROR : (work)%s\n", word);
                pkg.Release();
                return 1;
            }
            a = 0;
            while (*p != ' ') {
                a = a * 10 + *p - '0';
                p++;
            }
            p++;
            b = 0;
            while (*p != ' ') {
                b = b * 10 + *p - '0';
                p++;
            }
            p++;
            c = 0;
            TextByte next = *(TextByte *)p;
            TextByte digit = next;
            while (next.c != '\n') {
                p++;
                next = *(TextByte *)p;
                c = c * 10 + digit.c - '0';
                digit = next;
            }
            start[n] = a;
            end[n] = b;
            id[n] = c;
            p++;
            n++;
        } while (*p);
    }
    pkg.Release();
    return 0;
}

/* @implements 0x08a6f8 us _ZN13CMovieHardSub5ClearEPci
   WHAT IT DOES: Zeroes n bytes of buf. */
void CMovieHardSub::Clear(char *buf, int n)
{
    for (int i = 0; i < n; i++)
        buf[i] = 0;
}

/* The movie files by number. */
const char *g_movieFileNames[] = {
    "Movie/opening.pmf",
    "Movie/introduction.pmf",
    "Movie/intro_eng.pmf",
    "Movie/intro_fre.pmf",
    "Movie/intro_spa.pmf",
    "Movie/intro_ger.pmf",
    "Movie/intro_ita.pmf",
    "Movie/e3.pmf",
    "Movie/rage.pmf",
    "Movie/r4.pmf",
    "Movie/rave.pmf",
    "Movie/namcomuseum.pmf",
    "Movie/ending.pmf",
};

/* @implements 0x08a71c us StartMovie
   WHAT IT DOES: Starts movie number movie (1 picks the introduction in the system
   language) unless a player already exists: creates the player and marks it running.
   Returns 0. */
int StartMovie(int movie, int sound)
{
    if (g_movieState == -1 || g_movieState == 0) {
        g_movieRunStatus = 1;
        if (movie == 1) {
            switch (GetLanguage()) {
            case 2:
                g_movieNumber = 3;
                break;
            case 0:
            case 1:
            default:
                g_movieNumber = 2;
                break;
            case 3:
                g_movieNumber = 4;
                break;
            case 4:
                g_movieNumber = 5;
                break;
            case 5:
                g_movieNumber = 6;
                break;
            }
        } else {
            g_movieNumber = movie;
        }
        g_moviePlayer = new CMoviePlayer(g_movieFileNames[g_movieNumber], sound);
        g_moviePlayer->movie = g_movieNumber;
        g_movieState = 1;
    }
    return 0;
}

/* @implements 0x08a864 us StepMovie
   WHAT IT DOES: Steps the running movie once per game frame and draws its subtitles.
   Returns 1 while it plays; when it has finished, frees the player and the subtitles and
   returns -1; returns 0 when no movie runs. */
int StepMovie(void)
{
    if (g_movieState == 1 && g_moviePlayer) {
        if (g_moviePlayer->Update() == 1) {
            g_movieState = -1;
            if (g_movieNumber >= 1 && g_movieNumber <= 6)
                delete g_movieHardSub;
            delete g_moviePlayer;
            g_movieHasEnded = 1;
            g_moviePlayer = 0;
            return -1;
        }
        if (g_movieNumber >= 1 && g_movieNumber <= 6)
            g_movieHardSub->Draw();
        g_movieFramesPlayed++;
        return 1;
    }
    if (g_movieState == -1)
        g_movieState = 0;
    return 0;
}

/* @implements 0x08a998 us StopMovie
   WHAT IT DOES: Asks the running movie to stop. */
void StopMovie(void)
{
    if (g_movieState == 1)
        g_movieRunStatus = -10;
}

/* @implements 0x08a9c0 us GetMovieState
   WHAT IT DOES: Returns the movie state (1 while a movie runs). */
int GetMovieState(void)
{
    return g_movieState;
}

/* @draft 0x08a9cc us _ZN12CMoviePlayerC2EPKci
   WHAT IT DOES: Sets the movie up: the memory pool, sceMpeg with its ring buffer and the
   video (and sound) streams, the display ring, the stream feeder, the sound queue, the
   subtitles for the introduction movies and the four threads; then opens the file and
   starts playing. A failure records 5 (decoder) or 1 (file) in g_movieError and marks the movie
   finished. */
/* @draft 0x08ae24 us _ZN12CMoviePlayerC1EPKci
   WHAT IT DOES: The same constructor (complete object version).
   DRAFT (both): 1108 of 1112 bytes, 124 words, nearly all of them moved branches: retail keeps the
   hard subtitle arm in line, stores through the address of g_movieHardSub and reads it again for
   Load; ours puts the arm at the end (a block with a call is guessed at 30 percent). Storing through
   an inline function's reference changes nothing; leaving by goto on the range test is worse.
   Retail's exception table gives the call of CMovieHardSub's constructor a landing pad, so that
   class (0x08a3c0 to 0x08a71c) was compiled in a file of its own. With it split off and the store
   in a one turn loop, the loop stays: 1136 bytes. */
CMoviePlayer::CMoviePlayer(const char *name, int sound)
{
    displayThread = 0;
    readThread = 0;
    soundThread = 0;
    movieThread = 0;
    syncSema = 0;
    avcBuf = 0;
    g_movieHasSound = sound;
    g_movieError = 0;
    g_moviePhase = 0;
    ringData = 0;
    file.fd = -1;
    mpegData = 0;
    atracBuf = 0;
    frames = 0;
    g_movieVpl = new CMovieVpl;
    priority = sceKernelGetThreadCurrentPriority();
    if (sceMpegInit() != 0) {
        g_movieError = 5;
        goto done;
    }
    ringSize = sceMpegRingbufferQueryMemSize(320);
    if (ringSize < 0) {
        g_movieError = 5;
        goto done;
    }
    mpegSize = sceMpegQueryMemSize(0);
    if (mpegSize < 0) {
        g_movieError = 5;
        goto done;
    }
    ringData = malloc(ringSize);
    if (!ringData) {
        g_movieError = 5;
        goto done;
    }
    mpegData = g_movieVpl->Alloc(mpegSize);
    if (!mpegData) {
        g_movieError = 5;
        goto done;
    }
    if (sceMpegRingbufferConstruct(ring, 320, ringData, ringSize, ReadMoviePackets, &file) != 0) {
        g_movieError = 5;
        goto done;
    }
    if (sceMpegCreate(this, mpegData, mpegSize, ring, 512, 0, 0) != 0) {
        g_movieError = 5;
        goto done;
    }
    video = sceMpegRegistStream(this, 0, 0);
    if (!video) {
        g_movieError = 5;
        goto done;
    }
    if (g_movieHasSound) {
        audio = sceMpegRegistStream(this, 1, 0);
        if (!audio) {
            g_movieError = 5;
            goto done;
        }
    }
    avcBuf = sceMpegMallocAvcEsBuf(this);
    if (!avcBuf) {
        g_movieError = 5;
        goto done;
    }
    if (sceMpegInitAu(this, avcBuf, videoAu) != 0) {
        g_movieError = 5;
        goto done;
    }
    if (g_movieHasSound) {
        if (sceMpegQueryAtracEsSize(this, &atracSize, &atracOut) != 0) {
            g_movieError = 5;
            goto done;
        }
        atracBuf = memalign(64, atracSize);
        if (!atracBuf) {
            g_movieError = 5;
            goto done;
        }
        if (sceMpegInitAu(this, atracBuf, audioAu) != 0) {
            g_movieError = 5;
            goto done;
        }
    }
    streams.video = video;
    streams.videoAu = videoAu;
    streams.audio = audio;
    streams.audioAu = audioAu;
    syncSema = sceKernelCreateSema("sync_sema", 0, 0, 1, 0);
    g_movieDisplay = new CMovieDisplay(0x88000, 4, syncSema);
    g_mpegFeeder = new CMpegFeeder(ring);
    g_movieAudioQueue = new CAudioQueue(atracOut, 10, syncSema);
    if (g_movieNumber >= 1 && g_movieNumber <= 6) {
        g_movieHardSub = new CMovieHardSub;
        g_movieHardSub->Load();
    }
    displayThread = sceKernelCreateThread("displayThread", MovieDisplayThread, 62, 2048, 0, 0);
    readThread = sceKernelCreateThread("readThread", MovieReadThread, 65, 2048, 0, 0);
    movieThread = sceKernelCreateThread("movieThread", MovieDecodeThread, 63, 2048, 0, 0);
    if (g_movieHasSound)
        soundThread = sceKernelCreateThread("soundThread", MovieSoundThread, 61, 2048, 0, 0);
    if (file.MovieFileOpenStub(name, 1) < 0) {
        g_movieError = 1;
        goto done;
    }
    sceKernelChangeThreadPriority(sceKernelGetThreadId(), 64);
    if (Start(name) == -1)
        g_movieError = 1;
done:
    if (g_movieError)
        g_moviePhase = 2;
}

/* @implements 0x08b27c us _ZN12CMoviePlayer6UpdateEv
   WHAT IT DOES: Once the display ring is full and the stream buffered, starts the display;
   while playing, shows the next frame and counts frames. Returns 1 once the movie has
   finished, else 0. */
int CMoviePlayer::Update()
{
    if (g_moviePhase == 0) {
        if (Ready() == 0)
            g_moviePhase = 1;
    }
    if (g_moviePhase == 1)
        g_movieDisplay->Show();
    if (g_moviePhase == 2)
        return 1;
    if (g_moviePhase == 1) {
        if (g_movieDataReady)
            frames++;
    }
    return 0;
}

/* @implements 0x08b32c us _ZN12CMoviePlayerD2Ev
   WHAT IT DOES: Tears the movie down as far as it was set up: stops and deletes the threads
   and frees the display ring, feeder and sound queue (after a full start), then frees the
   decoder, its buffers and the memory pool, restores the thread priority and clears the
   screen. */
/* @implements 0x08b598 us _ZN12CMoviePlayerD1Ev
   WHAT IT DOES: The same destructor (complete object version). */
CMoviePlayer::~CMoviePlayer()
{
    int r;
    switch (g_movieError) {
    case 0:
    case 1:
        file.Close();
        if (g_movieHasSound)
            r = sceKernelWaitThreadEnd(soundThread, 0);
        if (r < 0)
            iprintf("Error : wait sound thread end %x\n", r);
        if (g_movieHasSound)
            sceKernelTerminateDeleteThread(soundThread);
        while (g_movieDisplay->busy == 1)
            ;
        sceKernelTerminateDeleteThread(displayThread);
        sceKernelTerminateDeleteThread(readThread);
        sceKernelTerminateDeleteThread(movieThread);
        delete g_mpegFeeder;
        g_mpegFeeder = 0;
        delete g_movieAudioQueue;
        g_movieAudioQueue = 0;
        delete g_movieDisplay;
        g_movieDisplay = 0;
    case 5:
        sceKernelDeleteSema(syncSema);
        if (g_movieHasSound && atracBuf)
            free(atracBuf);
        sceMpegFreeAvcEsBuf(this, avcBuf);
        sceMpegUnRegistStream(this, video);
        if (g_movieHasSound)
            sceMpegUnRegistStream(this, audio);
        sceMpegDelete(this);
        sceMpegRingbufferDestruct(ring);
        sceMpegFinish();
        if (ringData)
            free(ringData);
        g_moviePhase = 2;
        sceKernelChangeThreadPriority(sceKernelGetThreadId(), priority);
        delete g_movieVpl;
        g_movieVpl = 0;
        SwitchPixelFormat(1, 0);
        break;
    }
}

/* @implements 0x08b804 us _ZN12CMoviePlayer5StartEPKc
   WHAT IT DOES: Opens the movie file (retrying until it opens), finds the stream in it
   (retrying likewise), resets the display ring and the feeder and starts the threads. */
int CMoviePlayer::Start(const char *name)
{
    while (file.Open(name, 1) < 0)
        ;
    while (FindStream(this, &file, &streamSize) != 0)
        ;
    if (g_movieHasSound)
        g_movieAudioQueue->Reset();
    g_movieDisplay->Reset();
    g_mpegFeeder->Reset(streamSize);
    if (g_movieHasSound)
        sceKernelStartThread(soundThread, 32, g_movieAudioQueue);
    sceKernelStartThread(displayThread, 44, g_movieDisplay);
    sceKernelStartThread(readThread, 16, g_mpegFeeder);
    sceKernelStartThread(movieThread, 204, this);
    return 0;
}

/* @implements 0x08b910 us _ZN12CMoviePlayer5ReadyEv
   WHAT IT DOES: Once every display buffer is filled and the stream is either fully read or
   the ring buffer full, signals the display thread to start and returns 0; else -1. */
int CMoviePlayer::Ready()
{
    if (g_movieDisplay->Space() == 0) {
        bool idle = *g_mpegFeeder->state == 1 || sceMpegRingbufferAvailableSize(g_mpegFeeder->ring) == 0;

        if (idle) {
            sceKernelSignalSema(g_movieDisplay->start, 1);
            return 0;
        }
    }
    return -1;
}

/* @implements 0x08b98c us _ZN12CMoviePlayer10FindStreamEPvP10CMovieFilePi
   WHAT IT DOES: Reads the PMF header from the start of the file, gets the stream's offset
   and size from it and seeks the file to the stream. Returns 0, or -1 on any failure. */
int CMoviePlayer::FindStream(void *mpeg, CMovieFile *f, int *size)
{
    char head[2048];
    unsigned int offset;

    if (f->Seek(0, 0) < 0)
        return -1;
    if (f->Read(head, 2048) < 2048)
        return -1;
    if (sceMpegQueryStreamOffset(mpeg, head, &offset) != 0)
        return -1;
    if (sceMpegQueryStreamSize(head, size) != 0)
        return -1;
    if (f->Seek(0, 0) < 0)
        return -1;
    if (f->Seek(offset, 0) < 0)
        return -1;
    return 0;
}

/* @implements 0x08ba74 us MovieDecodeThread
   WHAT IT DOES: The movie thread: runs the decoder on its copy of the player. When the movie
   ends normally it waits for the other threads to end and returns 0; otherwise it flushes the
   streams when asked to (10) and returns 1.
   The separate `return 1` in the flush arm leaves a single-predecessor `return 1` block that
   ce2 (find_if_case_2) hoists above the r == 10 test, so the result lives in a1 as retail. */
int MovieDecodeThread(SceSize args, void *argp)
{
    CMoviePlayer *p = (CMoviePlayer *)argp;
    int r = p->Decode(p->ring, &p->streams);
    if (r != 0) {
        if (r == 10) {
            sceMpegFlushAllStream(p);
            return 1;
        }
        return 1;
    }
    if (g_movieHasSound)
        sceKernelWaitThreadEnd(p->soundThread, 0);
    sceKernelWaitThreadEnd(p->displayThread, 0);
    sceKernelWaitThreadEnd(p->readThread, 0);
    return 0;
}

/* Waits for the feeder while the stream is not all read and the ring buffer has room. */
static inline void mvp01WaitForPackets()
{
    if (*g_mpegFeeder->state != 1 && sceMpegRingbufferAvailableSize(g_mpegFeeder->ring) != 0)
        sceKernelWaitSema(g_mpegFeeder->sema, 1, 0);
}

/* @draft 0x08bb10 us _ZN12CMoviePlayer6DecodeEPvP12MovieStreams
   WHAT IT DOES: The decode loop: while the movie plays, decodes sound units into free sound
   buffers and video frames into free display buffers, waiting for the feeder when nothing
   could be decoded; stops when the stream has been read and the ring buffer drained. Then
   finishes the decoder into one last display buffer and sets the quit flags. Returns the
   play status (0 at a normal end), or -1 on a decoder error.
   HOW: the feeder is read from its global again after each library call.
   WAITS: on the feeder's and the display ring's semaphores
   entry: rb is the ring buffer, s the registered streams; exit: the other threads are told to
   quit, unless the decoder failed.
   DRAFT: 23 words, size equal: this and the high half of g_movieDisplay have each other's register
   (s4, s5): their priorities are 62.6 and 61.9, retail's the other way round. In the last
   sceMpegAvcDecode call the load of s->videoAu comes before the address of g_movieDecodeBuffer. */
int CMoviePlayer::Decode(void *rb, MovieStreams *s)
{
    int attr;
    void *abuf;
    int vattr;
    void *vbuf;
    int n;
    int first = 1;
    int status = g_movieRunStatus;

    while (status == 1) {
        if (*g_mpegFeeder->state == 1 && sceMpegRingbufferAvailableSize(rb) == 320) {
            status = 0;
            break;
        }
        if (g_movieHasSound == 1 && g_movieAudioQueue->Space() > 0
            && sceMpegGetAtracAu(this, s->audio, s->audioAu, &attr) == 0) {
            g_movieAudioQueue->Front(&abuf);
            if (sceMpegAtracDecode(this, s->audioAu, abuf, first) != 0) {
                g_moviePhase = 2;
                return -1;
            }
            if (!first)
                g_movieAudioQueue->Push();
            first = 0;
        } else {
            mvp01WaitForPackets();
        }
        if (g_movieDisplay->Space() > 0) {
            int r = sceMpegGetAvcAu(this, s->video, s->videoAu, &vattr);

            if (r == 0) {
                g_movieDisplay->Front(&vbuf);
                g_movieDecodeBuffer = vbuf;
                if (sceMpegAvcDecode(this, s->videoAu, 512, &g_movieDecodeBuffer, &n) != 0) {
                    g_moviePhase = 2;
                    return -1;
                }
                if (n == 1)
                    g_movieDisplay->Push();
            } else {
                if (r != (int)0x80618001)
                    return -1;
                mvp01WaitForPackets();
            }
        } else {
            mvp01WaitForPackets();
        }
        bool idle = *g_mpegFeeder->state == 1 || sceMpegRingbufferAvailableSize(g_mpegFeeder->ring) == 0;

        if (idle)
            sceKernelWaitSema(g_mpegFeeder->sema, 1, 0);
        status = g_movieRunStatus;
    }
    g_moviePhase = 2;
    sceKernelSignalSema(g_movieDisplay->start, 1);
    *g_mpegFeeder->state = 2;
    if (g_movieHasSound)
        *g_movieAudioQueue->quit = 1;
    for (;;) {
        if (g_movieDisplay->Front(&vbuf) > 0) {
            g_movieDecodeBuffer = vbuf;
            if (sceMpegAvcDecodeStop(this, 512, &g_movieDecodeBuffer, &n) != 0)
                return -1;
            if (n > 0)
                g_movieDisplay->Push();
            break;
        }
        sceKernelWaitSema(g_movieDisplay->wait, 1, 0);
    }
    *g_movieDisplay->quit = 1;
    return status;
}

/* @implements 0x08be98 us ReadMoviePackets
   WHAT IT DOES: The ring buffer callback: reads packets 2048 byte packets of the stream into
   data. A read that ends inside a packet is retried (holding the display) until it ends on a
   packet boundary. Returns the number of packets read.
   The two tests are joined with a non-short-circuit `&` (mod test first), and the display
   flag is cleared on every retry inside the loop (retail's store in the read call's slot). */
int ReadMoviePackets(void *data, int packets, void *param)
{
    CMovieFile *f = (CMovieFile *)param;
    int unit = 2048;
    int size = packets << 11;
    int r = f->Read(data, size);
    if ((r % unit != 0) & (r != -1)) {
        sceKernelWaitSema(g_movieDisplay->wait, 1, 0);
        do {
            g_movieDataReady = 0;
            r = f->Read(data, size);
        } while (r % unit != 0);
        g_movieDataReady = 1;
        sceKernelSignalSema(g_movieDisplay->wait, 1);
    }
    return r / unit;
}

/* @implements 0x08bfa8 us _ZN13CMovieHardSub4DrawEv
   WHAT IT DOES: Draws the subtitles whose time span holds the player's frame count: the
   message (one line lower when it has a single line) with its shadow offsets for modes 1
   and 2, after a debug print of the alpha. Returns 0.
   HOW: the number and the width follow the colour in DrawTextScaled's parameters. */
int CMovieHardSub::Draw()
{
    int frame = g_moviePlayer->frames;
    int n = count;
    for (int i = 0; i < n; i++) {
        if (frame >= start[i] && frame <= end[i]) {
            int lines = 2;
            if (g_movieShowSubtitles)
                lines = CountTextLines(g_movieTextLayer, id[i], 0);
            int lineY;
            if (lines == 1)
                lineY = oneLineY;
            else
                lineY = y;
            BeginCallList();
            if (shadowMode == 2 && g_movieShowSubtitles)
                DrawTextScaled(g_movieTextLayer, x - shadowOffset, lineY - shadowOffset, scale, scale, 1.0f, 1.0f, 1.0f, alpha, id[i], 0);
            if (shadowMode > 0 && g_movieShowSubtitles)
                DrawTextScaled(g_movieTextLayer, x + shadowOffset, lineY + shadowOffset, scale, scale, 1.0f, 1.0f, 1.0f, alpha, id[i], 0);
            DebugPrint(g_debugText, 0x400000, 2, 10, 0, "m_nAlpha : %.2f", alpha);
            if (g_movieShowSubtitles)
                DrawTextScaled(g_movieTextLayer, x, lineY, scale, scale, 0.0f, 0.0f, 0.0f, alpha, id[i], 480);
            EndCallList();
        }
    }
    return 0;
}

/* @implements 0x08c1c0 us _ZN11CMovieArena4InitEii
   WHAT IT DOES: Sets the buffer to size bytes at base and empties it. */
void CMovieArena::Init(int n, int b)
{
    base = b;
    size = n;
    start = b;
    end = b + n;
    cur = b;
    top = b + n;
}

/* @implements 0x08c1e0 us _ZN11CMovieArena4FreeEv
   WHAT IT DOES: Forgets the buffer. */
void CMovieArena::Free()
{
    base = 0;
    top = 0;
    cur = 0;
}

/* @implements 0x08c1f0 us _ZN11CMovieArena3GetEii
   WHAT IT DOES: Takes n bytes from the high end (high != 0) or the low end; returns their
   address. */
int CMovieArena::Get(int n, int high)
{
    int r;
    if (high) {
        top = top - n;
        r = top;
    } else {
        r = cur;
        cur = r + n;
    }
    return r;
}

/* @implements 0x08c21c us _ZN11CMovieArena10GetAlignedEii
   WHAT IT DOES: Takes n bytes from the low end at the next multiple of align. */
int CMovieArena::GetAligned(int align, int n)
{
    int mask = align > 0 ? align - 1 : 0;
    int r = cur;
    r = (r + mask) & ~mask;
    cur = r + n;
    return r;
}

/* @implements 0x08c250 us _ZN11CMovieArena5ResetEv
   WHAT IT DOES: Empties the buffer. */
void CMovieArena::Reset()
{
    cur = start;
    top = end;
}

/* @implements 0x08c264 us _ZN9CMovieVplC2Ev
   WHAT IT DOES: Creates the 256 KB "movie" pool in user partition 2. */
/* @implements 0x08c2a4 us _ZN9CMovieVplC1Ev
   WHAT IT DOES: The same constructor (complete object version). */
CMovieVpl::CMovieVpl()
{
    id = sceKernelCreateVpl("movie", 2, 0, 0x40000, 0);
}

/* @implements 0x08c2e4 us _ZN9CMovieVplD2Ev
   WHAT IT DOES: Deletes the pool if it was created. */
/* @implements 0x08c30c us _ZN9CMovieVplD1Ev
   WHAT IT DOES: The same destructor (complete object version). */
CMovieVpl::~CMovieVpl()
{
    if (id > 0)
        sceKernelDeleteVpl(id);
}

/* @implements 0x08c334 us _ZN9CMovieVpl5AllocEi
   WHAT IT DOES: Allocates size bytes from the pool without waiting; 0 when that fails. */
void *CMovieVpl::Alloc(int n)
{
    void *p;
    if (id <= 0)
        return 0;
    if (sceKernelAllocateVpl(id, n, &p, 0) != 0)
        return 0;
    return p;
}

/* @implements 0x08c378 us _ZN9CMovieVpl12AllocAlignedEii
   WHAT IT DOES: Allocates size bytes plus align from the pool and returns the first multiple
   of align inside; 0 when the allocation fails. */
void *CMovieVpl::AllocAligned(int align, int n)
{
    void *p;
    int mask = align > 0 ? align - 1 : 0;
    if (id > 0) {
        if (sceKernelAllocateVpl(id, n + align, &p, 0) != 0)
            return 0;
    }
    return (void *)(((int)p + mask) & ~mask);
}
