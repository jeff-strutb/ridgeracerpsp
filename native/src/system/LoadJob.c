/* The loading of files: the table of the packages and files of the game's archive, the loaders that
   make a package or a single file available, and the job that finishes one load each tick.

   The data lies converted and mapped in rrdata.bin, so a load is a lookup. The queue, its order and
   the tick a load ends on are kept, because screens wait for them. */
#include <stdlib.h>
#include <string.h>
#include "rr/rr_pack.h"
#include "system/FileIo.h"
#include "system/LoadJob.h"
#include "system/NetSession.h"

enum { MODE_LOOSE = 0, MODE_ARCHIVE = 2 };

Package g_packageTable[PACKAGE_COUNT];
File g_fileTable[FILE_COUNT];
int32_t g_packageCount = PACKAGE_COUNT;
int32_t g_fileCount = FILE_COUNT;
int32_t g_loadMode;
Wanted g_wantedList[64];
CLoadJob g_loadJob;

static void BeginSlot(CJob *self) { CLoadJob_Begin((CLoadJob *)self); }
static int  StepSlot(CJob *self)  { return CLoadJob_Step((CLoadJob *)self); }
static void EndSlot(CJob *self)   { CLoadJob_End((CLoadJob *)self); }

const CJobVtbl g_CLoadJobVtbl = { BeginSlot, StepSlot, EndSlot };

/* ---- loose files ---- */

/* @from 0x0015f8
   Reads a whole file into newly allocated memory and stores its size if asked; NULL and a size of 0
   when it cannot be opened. */
void *LoadFile(const char *name, int *sizeOut)
{
    int fd = OpenDataFile(name, 0, 2);
    int size;
    void *buf;

    if (fd < 0) {
        if (sizeOut)
            *sizeOut = 0;
        return NULL;
    }
    size = GetDataFileSize(fd);
    buf = malloc(size > 0 ? (size_t)size : 1);
    ReadDataFile(fd, buf, size);
    CloseDataFile(fd);
    if (sizeOut)
        *sizeOut = size;
    return buf;
}

/* @from 0x00177c
   The size of a file; 0 when it cannot be opened (the original stopped there). */
int GetFileSizeByName(const char *name)
{
    int fd = OpenDataFile(name, 0, 2);
    int size;

    if (fd < 0)
        return 0;
    size = GetDataFileSize(fd);
    CloseDataFile(fd);
    return size;
}

/* @from 0x001860
   The same as LoadFile. */
void *LoadFileWait(const char *name, int *sizeOut)
{
    return LoadFile(name, sizeOut);
}

/* @from 0x001ecc
   Reads a loose file. The load job counts it among its loads, as if it were still to come. */
void *QueueFileRead(const char *name, int *sizeOut)
{
    LoadRequest r = { LOAD_NONE, NULL };
    void *buf = LoadFile(name, sizeOut);

    CLoadJob_Add(&g_loadJob, &r);
    return buf;
}

/* ---- the load job ---- */

/* @from 0x002e64 0x002ebc
   An empty queue with nothing in progress. */
void CLoadJob_Init(CLoadJob *self)
{
    self->base.vt = &g_CLoadJobVtbl;
    self->head = 0;
    self->tail = 0;
    self->busy = false;
}

/* @from 0x001c1c */
void CLoadJob_Begin(CLoadJob *self)
{
    self->busy = false;
}

/* The files of a package of the archive. */
static void PlacePackage(CPackage *p)
{
    int i;

    if (p->package < 0)
        return;
    for (i = g_packageTable[p->package].first; i < g_packageTable[p->package].last; i++)
        CPackage_PlaceFile(p, i);
}

/* @from 0x001c24
   Once a tick: ends the load in progress, which makes its file or its package's files available, and
   takes the next one of the queue. Never over. */
int CLoadJob_Step(CLoadJob *self)
{
    if (self->busy) {
        LoadRequest r = self->e[self->head];

        self->busy = false;
        self->head = (self->head + 1) & 0xff;
        if (r.type == LOAD_FILE)
            FileLoaderPlace(r.owner);
        else if (r.type == LOAD_PACKAGE)
            PlacePackage(r.owner);
    }
    if (self->head != self->tail)
        self->busy = true;
    return 0;
}

/* @from 0x001e2c
   Nothing to do. */
void CLoadJob_End(CLoadJob *self)
{
    (void)self;
}

/* Adds a load to the queue. */
void CLoadJob_Push(CLoadJob *self, LoadRequest r)
{
    self->e[self->tail] = r;
    self->tail = (self->tail + 1) & 0xff;
}

void CLoadJob_Add(CLoadJob *self, const LoadRequest *r)
{
    CLoadJob_Push(self, *r);
}

/* @from 0x001e34
   Does every load of the queue, keeping the session with the other machines alive meanwhile. */
void WaitLoadJob(CLoadJob *job)
{
    while (job->busy || job->head != job->tail) {
        CLoadJob_Step(job);
        CNetSession_NetSessionFrame(&g_netSession);
    }
}

/* ---- the archive's tables ---- */

/* @from 0x001ff4
   Switches loading to the archive: fills the tables and clears every mark. */
void OpenArchive(void)
{
    g_loadMode = MODE_ARCHIVE;
    memcpy(g_packageTable, g_packageTableDisc, sizeof g_packageTable);
    memcpy(g_fileTable, g_fileTableDisc, sizeof g_fileTable);
    ClearWanted();
}

/* @from 0x00204c
   The data itself is closed by the platform. */
void CloseArchive(void)
{
    g_loadMode = MODE_LOOSE;
}

/* @from 0x002084
   The package of that name, -1 for none. */
int FindPackage(const char *name)
{
    int i;

    for (i = 0; i < g_packageCount; i++)
        if (strcmp(g_packageTable[i].name, name) == 0)
            return i;
    return -1;
}

/* @from 0x002108
   The memory a package took: its sectors, or for a compressed one the larger of its sectors and its
   unpacked size with room to unpack in place, and room for alignment. */
int PackageBufferSize(int package)
{
    Package *p;
    int size;

    if (package < 0)
        return 0;
    p = &g_packageTable[package];
    if (g_loadMode == MODE_ARCHIVE) {
        size = p->sectors << 11;
        if (p->packed != 0) {
            if (p->size + p->extra > size)
                size = p->size + p->extra;
            size += 127;
        }
        p->bufSize = size;
    }
    return p->bufSize;
}

/* @from 0x002184
   The file of that name in a package, -1 for none. */
int FindFileInPackage(const char *name, int package)
{
    int i;

    if (package < 0 || !name)
        return -1;
    for (i = g_packageTable[package].first; i < g_packageTable[package].last; i++)
        if (strcmp(g_fileTable[i].name, name) == 0)
            return i;
    return -1;
}

/* @from 0x00222c
   The same by the package's name. */
int FindFileIndex(const char *name, const char *package)
{
    return FindFileInPackage(name, FindPackage(package));
}

/* @from 0x002260
   The first file of that name in any package, -1 for none. */
int FindFileByName(const char *name)
{
    int i;

    for (i = 0; i < g_fileCount; i++)
        if (strcmp(g_fileTable[i].name, name) == 0)
            return i;
    return -1;
}

/* @from 0x0022e4
   A file's size on the disc. */
int GetFileSize(int file)
{
    return file < 0 ? 0 : g_fileTable[file].size;
}

/* ---- the list of what to load ---- */

/* @from 0x002304
   Clears every mark and the list. */
void ClearWanted(void)
{
    int i;

    for (i = 0; i < g_packageCount; i++)
        g_packageTable[i].wanted = 0;
    for (i = 0; i < g_fileCount; i++)
        g_fileTable[i].wanted = 0;
    memset(g_wantedList, 0, sizeof g_wantedList);
}

/* @from 0x002380
   Marks one file of a package as wanted. */
void WantFile(const char *name, const char *package)
{
    int i = FindFileIndex(name, package);

    if (i >= 0)
        g_fileTable[i].wanted = 1;
}

/* @from 0x0023d4
   Marks a whole package as wanted. */
void WantPackage(const char *package)
{
    int i = FindPackage(package);

    if (i >= 0)
        g_packageTable[i].wanted = 1;
}

static int AddWanted(int n, const char *file, const char *package)
{
    if (n < RR_COUNT(g_wantedList)) {
        g_wantedList[n].file = file;
        g_wantedList[n].package = package;
        n++;
    }
    return n;
}

/* @from 0x002410
   Builds the list from the marks: a whole package when it is wanted or every one of its files is,
   otherwise each wanted file by itself. */
void BuildWantedList(void)
{
    int n = 0;
    int i, j;

    for (i = 0; i < g_packageCount; i++) {
        const Package *p = &g_packageTable[i];

        if (!p->wanted) {
            if (p->first == p->last)
                continue;
            for (j = p->first; j < p->last; j++)
                if (!g_fileTable[j].wanted)
                    break;
            if (j < p->last) {
                for (j = p->first; j < p->last; j++)
                    if (g_fileTable[j].wanted == 1)
                        n = AddWanted(n, g_fileTable[j].name, p->name);
                continue;
            }
        }
        n = AddWanted(n, NULL, p->name);
    }
}

/* @from 0x002550
   One entry of the list. */
void GetWantedEntry(int i, const char **file, const char **package)
{
    *file = g_wantedList[i].file;
    *package = g_wantedList[i].package;
}

/* @from 0x002574
   The memory everything in the list took, with room to align each entry. */
int WantedBufferSize(void)
{
    const char *file, *package;
    int total = 0;
    int i;

    for (i = 0; i < RR_COUNT(g_wantedList); i++) {
        GetWantedEntry(i, &file, &package);
        if (!package)
            continue;
        if (!file)
            total += PackageBufferSize(FindPackage(package)) + 127;
        else
            total += GetFileSize(FindFileIndex(file, package)) + 127;
    }
    return total;
}

/* ---- packages and files in memory ---- */

/* Whether a file of the archive is converted as one of these kinds. */
static bool FileIs(int file, uint32_t kind)
{
    const RrPackFile *f = rr_pack_file(file);

    return f && f->kind == kind;
}

/* Whether a package is a car's: it has paint. */
static bool HasPaint(const Package *p)
{
    int i;

    for (i = p->first; i < p->last; i++)
        if (FileIs(i, RR_KIND_PALETTES))
            return true;
    return false;
}

/* A file's data. A car's paint and the textures it is put on are changed by the game, so each load
   gets its own copy of them; everything else is shared with the mapped file. */
static void *FileRoot(int file, bool painted)
{
    if (FileIs(file, RR_KIND_PALETTES) || (painted && FileIs(file, RR_KIND_TEXTURES)))
        return rr_pack_clone(file);
    return rr_pack_data(file);
}

static void DropRoot(void *root)
{
    if (root && !rr_pack_owns(root))
        rr_pack_clone_free(root);
}

/* Takes an owner that lets go of its data out of the queue; the load itself keeps its tick. */
static void ForgetLoads(const void *owner)
{
    int i;

    for (i = g_loadJob.head; i != g_loadJob.tail; i = (i + 1) & 0xff) {
        if (g_loadJob.e[i].owner == owner) {
            g_loadJob.e[i].type = LOAD_NONE;
            g_loadJob.e[i].owner = NULL;
        }
    }
}

/* No package. */
void CPackage_Init(CPackage *self)
{
    memset(self, 0, sizeof *self);
    self->package = -1;
}

void CPackage_Fini(CPackage *self)
{
    CPackage_Release(self);
}

/* @from 0x00260c
   Finds a package and gets ready to load it: no file of it is there yet. */
void CPackage_Allocate(CPackage *self, const char *name, StackHeap *heap, int fromTop)
{
    int i;

    (void)fromTop;
    self->heap = heap;
    self->package = FindPackage(name);
    self->raw = NULL;
    self->buf = self->package < 0 ? NULL : self;
    for (i = 0; i < RR_COUNT(self->files); i++)
        self->files[i] = NULL;
}

/* @from 0x0026cc
   Lets go of a package. */
void CPackage_Release(CPackage *self)
{
    int i;

    if (self->package == -1)
        return;
    ForgetLoads(self);
    self->package = -1;
    self->raw = NULL;
    self->buf = NULL;
    for (i = 0; i < RR_COUNT(self->files); i++) {
        DropRoot(self->files[i]);
        self->files[i] = NULL;
    }
}

/* @from 0x002734
   Queues the load of the package unless all its files are there, and unless asked not to waits for
   the queue. */
void CPackage_Load(CPackage *self, uint8_t nowait)
{
    LoadRequest r = { LOAD_PACKAGE, self };
    int i, n;

    if (self->package < 0)
        return;
    n = g_packageTable[self->package].last - g_packageTable[self->package].first;
    for (i = 0; i < n; i++)
        if (!self->files[i])
            break;
    if (i >= n)
        return;
    if (g_loadMode == MODE_ARCHIVE)
        CLoadJob_Add(&g_loadJob, &r);
    if (!nowait)
        WaitLoadJob(&g_loadJob);
}

/* @from 0x002a74
   Makes one file of the package available. */
void CPackage_PlaceFile(CPackage *self, int file)
{
    const Package *p;
    int i;

    if (self->package < 0)
        return;
    p = &g_packageTable[self->package];
    i = file - p->first;
    if (i < 0 || i >= RR_COUNT(self->files) || self->files[i])
        return;
    self->files[i] = FileRoot(file, HasPaint(p));
}

/* @from 0x002acc
   A file of a loaded package; NULL when it is not in it. */
void *CPackage_FindFile(CPackage *self, const char *name)
{
    int i = FindFileInPackage(name, self->package);

    if (i < 0)
        return NULL;
    return self->files[i - g_packageTable[self->package].first];
}

/* @from 0x002b34
   Finds a file and gets ready to load it. */
void FileLoaderAllocate(FileLoader *l, const char *name, int unused, StackHeap *heap, int fromTop)
{
    (void)unused; (void)fromTop;
    l->heap = heap;
    l->data = NULL;
    l->raw = NULL;
    l->buf = NULL;
    l->file = FindFileByName(name);
}

/* @from 0x002be8
   Lets go of the file. */
void FileLoaderRelease(FileLoader *l)
{
    if (l->file == -1)
        return;
    ForgetLoads(l);
    l->file = -1;
    DropRoot(l->data);
    l->data = NULL;
    l->raw = NULL;
}

/* @from 0x002c50
   Queues the load of the file unless it is there, and unless asked not to waits for the queue. */
void FileLoaderLoad(FileLoader *l, uint8_t nowait)
{
    LoadRequest r = { LOAD_FILE, l };

    if (l->data)
        return;
    if (g_loadMode == MODE_ARCHIVE)
        CLoadJob_Add(&g_loadJob, &r);
    if (!nowait)
        WaitLoadJob(&g_loadJob);
}

/* @from 0x002de4
   Makes the file available. */
void FileLoaderPlace(FileLoader *l)
{
    if (l->file == -1)
        l->data = NULL;
    else if (!l->data)
        l->data = FileRoot(l->file, false);
}

/* @from 0x002e5c
   The file's data, NULL while it is not loaded. */
void *FileLoaderData(FileLoader *l)
{
    return l->data;
}
