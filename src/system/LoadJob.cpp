/* The file loading object file (retail 0x001570 to 0x002fe8): the asynchronous disc reader,
   the table of packages and files inside RRP.DAT, the loaders that place a package or a single
   file in memory, the queue of compressed blocks waiting to be unpacked, and System::CLoadJob,
   the job that services all of it once per frame. */

#include <stdlib.h>
#include <string.h>

extern "C" {
int sceIoReadAsync(int fd, void *buf, int size);
int sceIoLseekAsync(int fd, long long offset, int whence);
void sceKernelDcacheWritebackAll(void);
int sceKernelCheckCallback(void);
int sceKernelDelayThread(int usec);
unsigned int sceKernelGetSystemTimeLow(void);

void NetSessionFrame(void *);
int FrameMicroseconds(void *job);
}

int OpenDataFile(const char *name, int flags, int mode);
int CloseDataFile(int fd);
int ReadDataFile(int fd, void *buf, int size);
int GetDataFileSize(int fd);
int WaitDataFileAsync(int fd, int wait, long long *res);

/* A mark in a two ended heap: which end, and how far it had grown. */
struct Mark {
    int side;
    int pos;
};

extern "C" {
Mark StackHeapMark(void *heap, int side);
void *StackHeapAlloc(void *heap, int size, int fromTop);
void StackHeapRelease(void *heap, Mark m);
}

typedef int (*IoDone)(int fd, int result, int arg);

/* One package of RRP.DAT (36 bytes). */
struct Package {
    const char *name;
    int sector;
    short sectors;
    short first;
    short last;
    short packed;
    int packedSize;
    int size;
    int extra;
    int bufSize;
    char wanted;
};

/* One file inside a package (24 bytes). */
struct File {
    const char *name;
    int sector;
    short sectors;
    short pad;
    int size;
    int offset;
    char wanted;
};

/* One entry of the list of what to load (8 bytes). */
struct Wanted {
    const char *file;
    const char *package;
};

/* A read request for the load job (48 bytes). */
struct Request {
    int type;
    void *owner;
    void *buf;
    const char *name;
    int file;
    int size;
    int sector;
    int sectors;
    short first;
    short last;
    int packedSize;
    unsigned char *packed;
    unsigned char *dest;
};

/* A compressed block being unpacked (16 bytes). */
struct Unpack {
    unsigned char *end;
    unsigned char *src;
    unsigned char *base;
    unsigned char *dst;
};

/* The queue of blocks waiting to be unpacked. */
struct UnpackQueue {
    Unpack work[32];
    Request req[32];
    int head;
    int tail;
    unsigned char timed;
    UnpackQueue() { head = 0; tail = 0; timed = 0; }
    bool Empty() { return tail == head; }
};

/* A package placed in memory: one archive entry of RRP.DAT whose files are found by name. */
class CPackage {
public:
    void Allocate(const char *name, void *heap, int fromTop);
    void Release();
    void PlaceFile(int file);
    void *FindFile(const char *name);
    int package;
    void *raw;
    unsigned char *buf;
    void *files[64];
    void *heap;
    Mark mark;
};

/* A single file placed in memory. */
struct FileLoader {
    int file;
    void *raw;
    unsigned char *buf;
    void *data;
    void *heap;
    Mark mark;
};

namespace Ng {
class CJob {
public:
    virtual void Begin() = 0;
    virtual int Step() = 0;
    virtual void End() = 0;
};
}

/* The load job's queue of reads. */
struct RequestRing {
    Request e[256];
    int head;
    int tail;
    RequestRing() { head = 0; tail = 0; }
    bool Empty() { return tail == head; }
    void TakeFront(Request *out) { *out = e[head]; }
    void Pop()
    {
        if (tail != head)
            head = (head + 1) & 0xff;
    }
    void Push(Request r)
    {
        e[tail++] = r;
        tail = (unsigned char)tail;
    }
};

namespace System {
class CLoadJob : public Ng::CJob {
public:
    CLoadJob() { busy = 0; }
    virtual void Begin();
    virtual int Step();
    virtual void End();
    void Push(Request r) { ring.Push(r); }
    void Add(const Request &r) { ring.Push(r); }
    Request cur;
    RequestRing ring;
    unsigned char busy;
};
}

/* The decoder of the packed format; it keeps no state of its own. */
struct Lz {
    void DecodeStep(unsigned char **dst, unsigned char **src);
};

/* The system clock, read through memory. */
static inline unsigned int Now()
{
    volatile unsigned int t = sceKernelGetSystemTimeLow();
    return t;
}

/* @implements 0x002edc us UnpackSteps
   WHAT IT DOES: Unpacks a compressed block, 100 steps at a time, until it is done or the time
   budget (in microseconds) runs out. Returns whether the block is finished.
   An inline function emitted out of line, so retail places it after the constructors. */
inline int UnpackSteps(Unpack *u, int budget)
{
    Lz lz;
    unsigned int start;
    int n;

    if (budget == 0x7fffffff) {
        while (u->src < u->end)
            lz.DecodeStep(&u->dst, &u->src);
    } else {
        start = Now();
        while ((int)(Now() - start) <= budget) {
            for (n = 0; n < 100; n++) {
                if (!(u->src < u->end))
                    goto done;
                lz.DecodeStep(&u->dst, &u->src);
            }
        }
    }
done:
    return u->src == u->end;
}


extern "C" {
void FileLoaderPlace(FileLoader *l);
}

extern void *g_mainLoopJob;
extern char g_netSession[];

extern IoDone g_asyncDone;
extern int g_asyncDoneArg;
extern int g_bytesRequested;
extern int g_asyncFd;
extern unsigned char g_fileReadBusy;
extern int g_archiveReadBusy;
extern int g_asyncResult;
extern void *g_archiveBuf;
extern int g_archiveBytes;
extern int g_archiveSeekPos;
extern int g_archiveRetrying;

extern int g_loadMode;
extern Package g_packageTable[];
extern File g_fileTable[];
extern int g_packageCount;
extern int g_fileCount;
extern int g_archiveFd;
extern Wanted g_wantedList[64];

UnpackQueue g_startupFlags;
System::CLoadJob g_loadJob;

extern "C" {

/* @implements 0x001570 us AsyncRead
   WHAT IT DOES: Starts an asynchronous read of the open file, remembering the function to call
   when it completes and its argument, and counts the bytes asked for. */
int AsyncRead(int fd, void *buf, int size, IoDone done, int arg)
{
    g_bytesRequested += size;
    g_asyncDone = done;
    g_asyncDoneArg = arg;
    sceIoReadAsync(fd, buf, size);
    return 0;
}

/* @implements 0x0015ac us AsyncSeek
   WHAT IT DOES: Starts an asynchronous seek in the open file, remembering the function to call
   when it completes and its argument. */
int AsyncSeek(int fd, int offset, int whence, IoDone done, int arg)
{
    g_asyncDone = done;
    g_asyncDoneArg = arg;
    sceIoLseekAsync(fd, offset, whence);
    return 0;
}

/* @implements 0x0015f8 us LoadFile
   WHAT IT DOES: Reads a whole file into a newly allocated buffer and returns it, storing its
   size if asked; when the file cannot be opened it returns nothing and a size of 0. */
void *LoadFile(const char *name, int *sizeOut)
{
    int fd, size;
    void *buf;

    fd = OpenDataFile(name, 0, 2);
    if (fd < 0) {
        *sizeOut = 0;
        return 0;
    }
    size = GetDataFileSize(fd);
    buf = malloc(size);
    ReadDataFile(fd, buf, size);
    CloseDataFile(fd);
    sceKernelDcacheWritebackAll();
    if (sizeOut)
        *sizeOut = size;
    return buf;
}

/* @implements 0x001698 us PollAsyncIo
   WHAT IT DOES: Polls the asynchronous read or seek in progress. When it has finished it calls
   the completion function with the bytes transferred (0 on an error). Returns 0 when nothing is
   in progress, 1 otherwise. */
int PollAsyncIo(void)
{
    long long res;
    int r;

    if (g_archiveReadBusy == 0 && g_fileReadBusy == 0)
        return 0;
    r = WaitDataFileAsync(g_asyncFd, 1, &res);
    if (r == 0) {
        if (g_asyncDone)
            g_asyncDone(g_asyncFd, (int)res, g_asyncDoneArg);
    } else if (r < 0) {
        if (g_asyncDone)
            g_asyncDone(g_asyncFd, 0, g_asyncDoneArg);
    }
    return 1;
}

/* @implements 0x001744 us OnFileReadDone
   WHAT IT DOES: Completion of a plain file read: closes the file, makes the data visible to
   the hardware and marks the reader idle. */
int OnFileReadDone(int unused, int result, int fd)
{
    g_asyncDone = 0;
    CloseDataFile(fd);
    sceKernelDcacheWritebackAll();
    g_fileReadBusy = 0;
    return 0;
}

/* @implements 0x00177c us GetFileSizeByName
   WHAT IT DOES: Returns the size of a file; stops the game if it cannot be opened. */
int GetFileSizeByName(const char *name)
{
    int fd, size;

    fd = OpenDataFile(name, 0, 2);
    if (fd < 0)
        for (;;)
            ;
    size = GetDataFileSize(fd);
    CloseDataFile(fd);
    return size;
}

/* @implements 0x0017d4 us StartFileRead
   WHAT IT DOES: Opens a file and starts reading it into the buffer in the background; the file
   is closed when the read completes. Stops the game if the file cannot be opened. */
void StartFileRead(void *buf, const char *name, int size)
{
    int fd;

    fd = OpenDataFile(name, 0, 2);
    if (fd < 0)
        for (;;)
            ;
    g_fileReadBusy = 1;
    g_asyncFd = fd;
    g_archiveReadBusy = 0;
    g_asyncResult = AsyncRead(fd, buf, size, OnFileReadDone, fd);
}

/* @implements 0x001860 us LoadFileWait
   WHAT IT DOES: Reads a whole file into a newly allocated buffer through the asynchronous
   reader, waiting for it, and returns the buffer (and its size if asked). */
void *LoadFileWait(const char *name, int *sizeOut)
{
    int size;
    void *buf;

    size = GetFileSizeByName(name);
    buf = malloc(size);
    StartFileRead(buf, name, size);
    while (PollAsyncIo())
        ;
    if (sizeOut)
        *sizeOut = size;
    return buf;
}

/* @implements 0x0018dc us OnArchiveReadDone
   WHAT IT DOES: Completion of a read from RRP.DAT: if fewer bytes arrived than asked for it
   reads again, otherwise the reader is idle and the data is made visible to the hardware. */
int OnArchiveReadDone(int fd, int result, int arg)
{
    g_asyncDone = 0;
    if (result == g_archiveBytes) {
        g_archiveReadBusy = 0;
        g_archiveRetrying = 0;
        sceKernelDcacheWritebackAll();
    } else {
        g_archiveRetrying = 1;
        g_asyncResult = AsyncRead(g_asyncFd, g_archiveBuf, g_archiveBytes, OnArchiveReadDone, 0);
    }
    return 0;
}

/* @implements 0x00195c us OnArchiveSeekDone
   WHAT IT DOES: Completion of a seek in RRP.DAT: if it did not reach the wanted position it
   seeks again, otherwise it starts reading the wanted bytes. */
int OnArchiveSeekDone(int fd, int result, int arg)
{
    g_asyncDone = 0;
    if (result == g_archiveSeekPos) {
        g_archiveRetrying = 0;
        g_asyncResult = AsyncRead(g_asyncFd, g_archiveBuf, g_archiveBytes, OnArchiveReadDone, 0);
    } else {
        g_archiveRetrying = 1;
        g_asyncResult = AsyncSeek(g_asyncFd, g_archiveSeekPos, 0, OnArchiveSeekDone, 0);
    }
    return 0;
}

/* @implements 0x0019f4 us StartArchiveRead
   WHAT IT DOES: Starts reading a run of 2048 byte sectors of RRP.DAT into the buffer in the
   background: a seek, then the read. */
void StartArchiveRead(void *buf, int sector, int sectors)
{
    g_archiveBuf = buf;
    g_archiveBytes = sectors << 11;
    g_archiveSeekPos = sector << 11;
    g_archiveReadBusy = 1;
    g_asyncResult = AsyncSeek(g_asyncFd, sector << 11, 0, OnArchiveSeekDone, 0);
}

/* @implements 0x001a60 us QueueUnpack
   WHAT IT DOES: Adds a compressed block that has just been read to the unpack queue: where the
   packed bytes start and end and where the unpacked data goes. */
void QueueUnpack(UnpackQueue *q, Request r)
{
    q->req[q->tail] = r;
    int t = q->tail;
    unsigned char *p = q->req[t].packed;
    int n = q->req[t].packedSize;
    unsigned char *d = q->req[t].dest;
    Unpack *u = &q->work[t];
    u->end = p + n;
    u->src = p;
    u->base = d;
    u->dst = d;
    q->tail = (t + 1) & 31;
}

/* @implements 0x001b3c us StepUnpack
   WHAT IT DOES: Unpacks the block at the head of the queue for whatever time is left in this
   frame (or without limit when the queue is not timed). When the block is done it records where
   each file of its package now lies and moves to the next block. */
void StepUnpack(UnpackQueue *q)
{
    int budget;
    Request *r;
    int i;

    if (!q->Empty()) {
        budget = 15800 - FrameMicroseconds(g_mainLoopJob);
        if (budget < 0)
            budget = 15800;
        if (q->timed == 0)
            budget = 0x7fffffff;
        if (UnpackSteps(&q->work[q->head], budget)) {
            r = &q->req[q->head];
            for (i = r->first; i < r->last; i++)
                ((CPackage *)r->owner)->PlaceFile(i);
            q->head = (q->head + 1) & 31;
        }
    }
}

}

/* @implements 0x001c1c us CLoadJob5Begin
   WHAT IT DOES: Starts the load job with nothing in progress. */
void System::CLoadJob::Begin()
{
    busy = 0;
}

/* @draft 0x001c24 us CLoadJob4Step
   WHAT IT DOES: Runs once per frame. It services system callbacks and the unpack queue; when a
   read has finished it records the result (a single file is ready, a package's files are
   placed, or a compressed package is queued for unpacking) and then starts the next queued
   read, from RRP.DAT or from a loose file. Never reports itself finished.
   Remaining difference: the delay slot of the empty ring test takes the return path's
   lw ra (one word longer), the slot address is formed base first (addu a2,s1,v0, retail
   addu a2,v0,s1), and the package loop counter lands in s2 instead of s3. The pointer r
   to cur reproduces retail's s2 = this+4 on every path into the start code.
   Also tried: busy as bool with one ring pointer for Pop and TakeFront: 504 bytes against 520,
   not kept. */
int System::CLoadJob::Step()
{
    Request *r;

    sceKernelCheckCallback();
    StepUnpack(&g_startupFlags);
    if (busy == 1) {
        if (PollAsyncIo())
            return 0;
        busy = 0;
        ring.Pop();
        if (cur.type == 1) {
            FileLoaderPlace((FileLoader *)cur.owner);
        } else if (cur.type == 2) {
            if (g_loadMode == 2) {
                if (cur.packedSize) {
                    QueueUnpack(&g_startupFlags, cur);
                } else {
                    int i;
                    for (i = cur.first; i < cur.last; i++)
                        ((CPackage *)cur.owner)->PlaceFile(i);
                }
            } else {
                ((CPackage *)cur.owner)->PlaceFile(cur.file);
            }
        }
    }
    r = &cur;
    if (ring.Empty())
        return 0;
    ring.TakeFront(r);
    int mode = g_loadMode;
    busy = 1;
    if (mode == 2)
        StartArchiveRead(cur.buf, cur.sector, cur.sectors);
    else
        StartFileRead(cur.buf, cur.name, cur.size);
    return 0;
}

/* @implements 0x001e2c us CLoadJob3End
   WHAT IT DOES: Nothing to do when the load job stops. */
void System::CLoadJob::End()
{
}

extern "C" {

/* @implements 0x001e34 us WaitLoadJob
   WHAT IT DOES: Waits until every queued read and every queued unpack has finished, stepping
   the load job by hand and keeping the pad alive meanwhile. */
void WaitLoadJob(System::CLoadJob *job)
{
    while (job->busy || !job->ring.Empty() || !g_startupFlags.Empty()) {
        job->Step();
        NetSessionFrame(g_netSession);
        sceKernelDelayThread(100);
    }
}

/* @implements 0x001ecc us QueueFileRead
   WHAT IT DOES: Allocates a buffer the size of a loose file and queues a read of the file into
   it; returns the buffer, and its size if asked. */
void *QueueFileRead(const char *name, int *sizeOut)
{
    int size;
    void *buf;

    size = GetFileSizeByName(name);
    buf = malloc(size);
    Request r = { 0, 0, buf, name, 0, size };
    g_loadJob.Add(r);
    if (sizeOut)
        *sizeOut = size;
    return buf;
}

/* @implements 0x001ff4 us OpenArchive
   WHAT IT DOES: Switches loading to the RRP.DAT archive: opens it (stopping the game if it is
   missing), makes it the reader's file and clears every load request. */
void OpenArchive(void)
{
    void ClearWanted(void);

    g_loadMode = 2;
    g_archiveFd = OpenDataFile("RRP.DAT", 0, 2);
    if (g_archiveFd < 0)
        for (;;)
            ;
    g_asyncFd = g_archiveFd;
    ClearWanted();
}

/* @implements 0x00204c us CloseArchive
   WHAT IT DOES: Closes the RRP.DAT archive if loading uses it. */
void CloseArchive(void)
{
    if (g_loadMode == 2)
        CloseDataFile(g_archiveFd);
}

/* @implements 0x002084 us FindPackage
   WHAT IT DOES: Finds a package by name; -1 if there is none. */
int FindPackage(const char *name)
{
    int i;

    for (i = 0; i < g_packageCount; i++)
        if (strcmp(g_packageTable[i].name, name) == 0)
            return i;
    return -1;
}

/* @implements 0x002108 us PackageBufferSize
   WHAT IT DOES: Returns the memory a package needs. From RRP.DAT that is its sectors, or for a
   compressed package the larger of its sectors and its unpacked size plus the packed data,
   with room for alignment; the result is remembered. */
int PackageBufferSize(int i)
{
    if (g_loadMode == 2) {
        if (g_packageTable[i].packed == 0) {
            g_packageTable[i].bufSize = g_packageTable[i].sectors << 11;
        } else {
            int a = g_packageTable[i].size + g_packageTable[i].extra;
            if (a < g_packageTable[i].sectors << 11)
                a = g_packageTable[i].sectors << 11;
            g_packageTable[i].bufSize = a + 127;
        }
    }
    return g_packageTable[i].bufSize;
}

/* @implements 0x002184 us FindFileInPackage
   WHAT IT DOES: Finds a file by name among the files of one package; -1 if it is not there. */
int FindFileInPackage(const char *name, int package)
{
    int i;
    int last = g_packageTable[package].last;

    for (i = g_packageTable[package].first; i < last; i++)
        if (strcmp(g_fileTable[i].name, name) == 0)
            return i;
    return -1;
}

/* @implements 0x00222c us FindFileIndex
   WHAT IT DOES: Finds a file by its name and its package's name. */
int FindFileIndex(const char *name, const char *package)
{
    return FindFileInPackage(name, FindPackage(package));
}

/* @implements 0x002260 us FindFileByName
   WHAT IT DOES: Finds a file by name among all files; -1 if there is none. */
int FindFileByName(const char *name)
{
    int i;

    for (i = 0; i < g_fileCount; i++)
        if (strcmp(g_fileTable[i].name, name) == 0)
            return i;
    return -1;
}

}

/* @implements 0x0022e4 us _Z11GetFileSizei
   WHAT IT DOES: Returns the size of a file. */
int GetFileSize(int i)
{
    return g_fileTable[i].size;
}

extern "C" {

/* @implements 0x002304 us ClearWanted
   WHAT IT DOES: Clears every package and file wanted mark and the list of what to load. */
void ClearWanted(void)
{
    int i;

    for (i = 0; i < g_packageCount; i++)
        g_packageTable[i].wanted = 0;
    for (i = 0; i < g_fileCount; i++)
        g_fileTable[i].wanted = 0;
    for (i = 0; i < 64; i++) {
        g_wantedList[i].file = 0;
        g_wantedList[i].package = 0;
    }
}

/* @implements 0x002380 us WantFile
   WHAT IT DOES: Marks one file of a package as wanted. */
void WantFile(const char *name, const char *package)
{
    g_fileTable[FindFileInPackage(name, FindPackage(package))].wanted = 1;
}

/* @implements 0x0023d4 us WantPackage
   WHAT IT DOES: Marks a whole package as wanted. */
void WantPackage(const char *package)
{
    g_packageTable[FindPackage(package)].wanted = 1;
}

/* @implements 0x002410 us BuildWantedList
   WHAT IT DOES: Builds the list of what to load from the wanted marks: a whole package when it
   is wanted or every one of its files is, otherwise each wanted file on its own. */
void BuildWantedList(void)
{
    int n = 0;
    int i, j;

    for (i = 0; i < g_packageCount; i++) {
        if (!g_packageTable[i].wanted) {
            int first = g_packageTable[i].first, last = g_packageTable[i].last;
            if (first == last)
                continue;
            for (j = first; j < last; j++)
                if (!g_fileTable[j].wanted)
                    break;
            if (j < last) {
                for (j = first; j < last; j++) {
                    if (g_fileTable[j].wanted == 1) {
                        g_wantedList[n].file = g_fileTable[j].name;
                        g_wantedList[n].package = g_packageTable[i].name;
                        n++;
                    }
                }
                continue;
            }
        }
        g_wantedList[n].package = g_packageTable[i].name;
        g_wantedList[n].file = 0;
        n++;
    }
}

/* @implements 0x002550 us GetWantedEntry
   WHAT IT DOES: Returns one entry of the list of what to load. */
void GetWantedEntry(int i, const char **file, const char **package)
{
    *file = g_wantedList[i].file;
    *package = g_wantedList[i].package;
}

/* @implements 0x002574 us WantedBufferSize
   WHAT IT DOES: Adds up the memory every entry of the list of what to load needs, with room
   for each to be aligned. */
int WantedBufferSize(void)
{
    int total = 0;
    int i;
    const char *file, *package;

    for (i = 0; i < 64; i++) {
        GetWantedEntry(i, &file, &package);
        if (package) {
            if (file == 0)
                total += PackageBufferSize(FindPackage(package)) + 127;
            else
                total += GetFileSize(FindFileIndex(file, package)) + 127;
        }
    }
    return total;
}

}

/* @implements 0x00260c us _ZN8CPackage8AllocateEPKcPvi
   WHAT IT DOES: Prepares to load a package: finds it and allocates its buffer, from the given
   heap or with malloc, aligned to 128 bytes; no file of it is placed yet. */
void CPackage::Allocate(const char *name, void *heap, int fromTop)
{
    CPackage *l = this;
    int size;
    int i;

    l->heap = heap;
    l->package = FindPackage(name);
    size = PackageBufferSize(l->package);
    if (l->heap) {
        Mark m = StackHeapMark(l->heap, 0);
        l->mark = m;
        l->raw = StackHeapAlloc(l->heap, size + 127, fromTop);
    } else {
        l->raw = malloc(size + 127);
    }
    l->buf = (unsigned char *)(((int)l->raw + 127) & -128);
    for (i = 0; i < 64; i++)
        l->files[i] = 0;
}

/* @implements 0x0026cc us _ZN8CPackage7ReleaseEv
   WHAT IT DOES: Releases a package's buffer, back to its heap or with free. */
void CPackage::Release()
{
    CPackage *l = this;
    if (l->package == -1)
        return;
    l->package = -1;
    if (l->heap)
        StackHeapRelease(l->heap, l->mark);
    else
        free(l->raw);
    l->raw = 0;
}

extern "C" {

/* @draft 0x002734 us f_002734
   WHAT IT DOES: Queues the read of a package from RRP.DAT unless all its files are already
   placed. A compressed package is read to the end of its buffer, to be unpacked to the start.
   Unless asked not to, it waits for the loading to finish.
   Remaining difference: register allocation only. The file count is computed into v1
   (retail a0, with the pointer in v1), and the request fields are loaded with lhu and
   stored in a different order than retail's lh loads. `last - first` compiles identically to
   the current spelling. Int accessors for first and last give retail's lh loads, but as many
   words differ. Also tried: a Request filled by an inline member with int parameters, and int
   locals for the packed request: both lose one of retail's two copies of the request (784 bytes
   against 832), not kept. */
void f_002734(CPackage *l, unsigned char nowait)
{
    int n = -(g_packageTable[l->package].first - g_packageTable[l->package].last);
    int i;

    for (i = 0; i < n; i++)
        if (l->files[i] == 0)
            break;
    if (i >= n)
        return;
    if (g_loadMode == 2) {
        Package *p = &g_packageTable[l->package];
        if (p->packed == 0) {
            Request r = { g_loadMode, l, l->buf, 0, 0, 0, p->sector, p->sectors, p->first, p->last };
            g_loadJob.Add(r);
        } else {
            unsigned char *at = (unsigned char *)(((int)(l->buf + p->size + p->extra - (p->sectors << 11)) + 127) & -128);
            Request r = { g_loadMode, l, at, 0, 0, 0, p->sector, p->sectors, p->first, p->last,
                          p->packedSize, at + (p->sectors << 11) - p->packedSize, l->buf };
            g_loadJob.Add(r);
        }
    }
    if (!nowait)
        WaitLoadJob(&g_loadJob);
}

}

/* @implements 0x002a74 us _ZN8CPackage9PlaceFileEi
   WHAT IT DOES: Records where one file of a loaded package lies in its buffer. */
void CPackage::PlaceFile(int file)
{
    CPackage *l = this;
    int off = g_fileTable[file].offset;
    l->files[file - g_packageTable[l->package].first] = l->buf + off;
}

/* @implements 0x002acc us _ZN8CPackage8FindFileEPKc
   WHAT IT DOES: Returns where a file of a loaded package lies; 0 if it is not in the
   package. */
void *CPackage::FindFile(const char *name)
{
    CPackage *l = this;
    int i = FindFileInPackage(name, l->package);

    if (i < 0)
        return 0;
    return l->files[i - g_packageTable[l->package].first];
}

extern "C" {

/* @implements 0x002b34 us FileLoaderAllocate
   WHAT IT DOES: Prepares to load a single file: finds it and allocates its buffer, from the
   given heap or with malloc, aligned to 128 bytes. */
void FileLoaderAllocate(FileLoader *l, const char *name, int unused, void *heap, int fromTop)
{
    int size;

    l->heap = heap;
    l->data = 0;
    l->file = FindFileByName(name);
    size = GetFileSize(l->file);
    if (l->heap) {
        Mark m = StackHeapMark(l->heap, 0);
        l->mark = m;
        l->raw = StackHeapAlloc(l->heap, size + 127, fromTop);
    } else {
        l->raw = malloc(size + 127);
    }
    l->buf = (unsigned char *)(((int)l->raw + 127) & -128);
}

/* @implements 0x002be8 us FileLoaderRelease
   WHAT IT DOES: Releases a single file's buffer, back to its heap or with free. */
void FileLoaderRelease(FileLoader *l)
{
    if (l->file == -1)
        return;
    l->file = -1;
    if (l->heap)
        StackHeapRelease(l->heap, l->mark);
    else
        free(l->raw);
    l->raw = 0;
}

/* @implements 0x002c50 us FileLoaderLoad
   WHAT IT DOES: Queues the read of a single file from RRP.DAT unless it is already loaded and,
   unless asked not to, waits for the loading to finish. */
void FileLoaderLoad(FileLoader *l, unsigned char nowait)
{
    if (l->data)
        return;
    if (g_loadMode == 2) {
        File *f = &g_fileTable[l->file];
        Request r = { 1, l, l->buf, 0, 0, 0, f->sector, f->sectors, l->file, l->file + 1, 0, 0, 0 };
        g_loadJob.Add(r);
    }
    if (!nowait)
        WaitLoadJob(&g_loadJob);
}

/* @implements 0x002de4 us FileLoaderPlace
   WHAT IT DOES: Records where a single file's data starts once it is read: the sector read
   from RRP.DAT starts the file's offset within its first sector early. */
void FileLoaderPlace(FileLoader *l)
{
    if (g_loadMode != 2) {
        l->data = l->buf;
        return;
    }
    if (l->file == -1) {
        l->data = 0;
        return;
    }
    l->data = l->buf + g_fileTable[l->file].offset % 2048;
}

/* @implements 0x002e5c us FileLoaderData
   WHAT IT DOES: Returns a single file's data, or 0 while it is not loaded. */
void *FileLoaderData(FileLoader *l)
{
    return l->data;
}

}

/* @draft 0x002e64 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the unpack queue and the load job, both empty.
   Remaining difference: the seven stores are scheduled in another order (retail: ring tail,
   queue flag, queue head, queue tail, vptr, busy, ring head; here the vptr comes first).
   Constructor spellings, member init lists and declaration orders were tried.
   2026-11-16: sched1 (interblock) hoists the vtable address HIGH/LO (insns 96/97) above the
   guard's branch, so the vptr store is ready at t=0 in the store block and goes first; reload
   then rematerialises the address next to the store. Retail's order is what the store block
   gives when the vtable address is computed inside it (zero stores fill its two cycles). */

/* @implements 0x002ebc us _GLOBAL__I
   WHAT IT DOES: Runs the constructors of this object file's globals at startup. */
