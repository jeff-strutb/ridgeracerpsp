/* LoadJob.h: the packages and files of RRP.DAT, and the job that loads them.
 *
 * The data lies converted in rrdata.bin, which is mapped, so a load is only a lookup. What the
 * game sees is kept: a load asked for with nowait is done when the load job steps next, and
 * WaitLoadJob does all of them at once. Package and file numbers are those of g_packageTable and
 * g_fileTable, which rr_pack.h uses too. The disc reader itself (AsyncRead, AsyncSeek,
 * StartArchiveRead, OnArchiveReadDone, OnArchiveSeekDone, PollAsyncIo, OnFileReadDone,
 * StartFileRead) and the unpacker (QueueUnpack, StepUnpack, UnpackSteps, Lz) have no native form. */
#ifndef SYSTEM_LOADJOB_H
#define SYSTEM_LOADJOB_H

#include "rr/rr_types.h"
#include "system/GameModeJob.h"         /* CJob */
#include "system/StackHeap.h"

/* One package of RRP.DAT. */
typedef struct Package {
    const char *name;
    int32_t sector;                     /* of 2048 bytes */
    int16_t sectors;
    int16_t first, last;                /* its files */
    int16_t packed;                     /* compressed */
    int32_t packedSize;
    int32_t size;
    int32_t extra;
    int32_t bufSize;                    /* PackageBufferSize's answer, once asked for */
    char wanted;
} Package;
RR_SIZE32(Package, 0x24);

/* One file of a package. */
typedef struct File {
    const char *name;
    int32_t sector;
    int16_t sectors;
    int16_t pad;                        /* its alignment: 0x40 or 0x800 */
    int32_t size;
    int32_t offset;
    char wanted;
} File;
RR_SIZE32(File, 0x18);

/* One entry of the list of what to load: file NULL is the whole package. */
typedef struct Wanted {
    const char *file;
    const char *package;
} Wanted;
RR_SIZE32(Wanted, 0x8);

enum { PACKAGE_COUNT = 868, FILE_COUNT = 2841 };
/* The game marks entries as wanted and remembers sizes, so LoadJob.c fills these from the tables of
   the program (0x1b8c04 and 0x1c0614) when it starts. */
extern Package g_packageTable[PACKAGE_COUNT];
extern File g_fileTable[FILE_COUNT];
extern const Package g_packageTableDisc[PACKAGE_COUNT] RR_DATA(0x1b8c04);
extern const File g_fileTableDisc[FILE_COUNT] RR_DATA(0x1c0614);
extern int32_t g_packageCount, g_fileCount;
extern int32_t g_loadMode;              /* 2: from the archive (OpenArchive sets it), else loose files */
extern Wanted g_wantedList[64];

/* A package in memory: its files are found by name. */
typedef struct CPackage {
    int32_t package;                    /* -1: none */
    void *raw;                          /* the original's buffer; NULL here */
    void *buf;                          /* not NULL while a package is allocated */
    void *files[64];                    /* its files' root objects, NULL until loaded and for a
                                           file with nothing in it */
    StackHeap *heap;
    HeapMark mark;
} CPackage;
RR_SIZE32(CPackage, 0x118);
RR_OFF32(CPackage, files, 0xc);
RR_OFF32(CPackage, heap, 0x10c);

void CPackage_Init(CPackage *self);
void CPackage_Fini(CPackage *self);     /* releases it */
/* Gets ready to load a package. The heap is only noted: files are not copied into it. */
void CPackage_Allocate(CPackage *self, const char *name, StackHeap *heap, int fromTop);
void CPackage_Release(CPackage *self);
/* Loads all its files (the game also calls this LoadPackage); with nowait, when the load job steps. */
void CPackage_Load(CPackage *self, uint8_t nowait);
void CPackage_PlaceFile(CPackage *self, int file);
void *CPackage_FindFile(CPackage *self, const char *name);      /* NULL: not in it, or not loaded */

/* A single file in memory. */
typedef struct FileLoader {
    int32_t file;
    void *raw;
    uint8_t *buf;
    void *data;                         /* NULL until loaded */
    StackHeap *heap;
    HeapMark mark;
} FileLoader;
RR_SIZE32(FileLoader, 0x1c);

void FileLoaderAllocate(FileLoader *l, const char *name, int unused, StackHeap *heap, int fromTop);
void FileLoaderRelease(FileLoader *l);
void FileLoaderLoad(FileLoader *l, uint8_t nowait);
void FileLoaderPlace(FileLoader *l);
void *FileLoaderData(FileLoader *l);

/* A load the job has not done yet. */
typedef enum LoadType { LOAD_NONE, LOAD_FILE, LOAD_PACKAGE } LoadType;
typedef struct LoadRequest {
    int32_t type;                       /* LoadType */
    void *owner;                        /* its FileLoader or CPackage */
} LoadRequest;

/* System::CLoadJob. */
typedef struct CLoadJob {
    CJob base;
    LoadRequest e[256];
    int32_t head, tail;
    bool busy;
} CLoadJob;
extern CLoadJob g_loadJob;
extern const CJobVtbl g_CLoadJobVtbl;

void CLoadJob_Init(CLoadJob *self);
void CLoadJob_Begin(CLoadJob *self);
int  CLoadJob_Step(CLoadJob *self);     /* always 0 */
void CLoadJob_End(CLoadJob *self);
void CLoadJob_Push(CLoadJob *self, LoadRequest r);
void CLoadJob_Add(CLoadJob *self, const LoadRequest *r);
void WaitLoadJob(CLoadJob *job);

/* Loose files, whole, into malloc'd memory; NULL and a size of 0 when there is none. */
void *LoadFile(const char *name, int *sizeOut);
void *LoadFileWait(const char *name, int *sizeOut);
void *QueueFileRead(const char *name, int *sizeOut);
int   GetFileSizeByName(const char *name);

void OpenArchive(void);                 /* opens the data and fills the two tables */
void CloseArchive(void);
int  FindPackage(const char *name);                             /* -1: none, as all of these */
int  PackageBufferSize(int package);
int  FindFileInPackage(const char *name, int package);
int  FindFileIndex(const char *name, const char *package);
int  FindFileByName(const char *name);
int  GetFileSize(int file);             /* on the disc */

void ClearWanted(void);
void WantFile(const char *name, const char *package);
void WantPackage(const char *package);
void BuildWantedList(void);
void GetWantedEntry(int i, const char **file, const char **package);
int  WantedBufferSize(void);

#endif
