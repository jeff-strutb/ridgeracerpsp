/* Files of the data folder. A name is looked up among the long files inside rrdata.bin first, then
   as a file beside the program. A file is a small number for the game. */
#include <stdio.h>
#include <string.h>
#include "host/host.h"
#include "rr/rr_pack.h"
#include "system/FileIo.h"

char g_dataDir[256];

typedef struct DataFile {
    enum { SLOT_FREE, SLOT_BLOB, SLOT_LOOSE, SLOT_CLOSED } kind;
    int blob;
    FILE *f;
    int64_t pos, size;
    bool pending;               /* an operation whose result WaitDataFileAsync has not given yet */
    int64_t result;
} DataFile;
static DataFile s_file[16];

static DataFile *FileOf(int fd)
{
    if (fd < 0 || fd >= RR_COUNT(s_file) || s_file[fd].kind == SLOT_FREE)
        return NULL;
    return &s_file[fd];
}

/* @from 0x0277c4
   Opens the game's data, unless that is done: 0, or negative. */
int MountDisc(void)
{
    if (rr_pack_package_count() > 0 || rr_pack_open(NULL))
        return 0;
    fprintf(stderr, "ERROR : %s\n", rr_pack_error());
    return -1;
}

/* @from 0x027830
   Closes the files still open. The data stays open for the platform, which closes it last. */
void RemoveDiscMapping(void)
{
    int i;

    for (i = 0; i < RR_COUNT(s_file); i++)
        CloseDataFile(i);
}

/* @from 0x027850
   Opens a file for reading by its path in the data folder: one slash at its start is dropped and
   backslashes become slashes. Opening for writing is refused with -1, as is a file that is not
   there. */
int OpenDataFile(const char *name, int write, int mode)
{
    char path[1024], *p;
    DataFile *s;
    int dir, fd, i;

    (void)mode;
    if (write) {
        fputs("ERROR : Cannot open write file\n", stderr);
        return -1;
    }
    name += name[0] == '/' || name[0] == '\\';
    dir = snprintf(path, sizeof path, "%s/%s", host_resource_dir(), g_dataDir);
    if (dir < 0 || dir + strlen(name) >= sizeof path)
        return -1;
    strcpy(path + dir, name);
    for (p = path + dir; *p; p++)
        if (*p == '\\')
            *p = '/';

    fd = -1;
    for (i = 0; i < RR_COUNT(s_file); i++) {
        if (s_file[i].kind == SLOT_FREE) {
            fd = i;
            break;
        }
        if (s_file[i].kind == SLOT_CLOSED && fd < 0)
            fd = i;
    }
    if (fd < 0)
        return -1;
    s = &s_file[fd];
    memset(s, 0, sizeof *s);
    s->blob = rr_blob_find(path + dir);
    if (s->blob >= 0) {
        s->kind = SLOT_BLOB;
        s->size = (int64_t)rr_blob_size(s->blob);
        return fd;
    }
    s->f = host_fopen(path, "rb");
    if (!s->f) {
        fprintf(stderr, "ERROR : %s cannot be opened\n", path);
        return -1;
    }
    s->kind = SLOT_LOOSE;
    fseek(s->f, 0, SEEK_END);
    s->size = ftell(s->f);
    return fd;
}

static void CloseSlot(DataFile *s)
{
    if (s->f)
        fclose(s->f);
    memset(s, 0, sizeof *s);
}

/* @from 0x02793c
   Closes a file. */
void CloseDataFile(int fd)
{
    DataFile *s = FileOf(fd);

    if (s)
        CloseSlot(s);
}

/* @from 0x027958
   Reads up to size bytes; returns how many, or -1. */
int ReadDataFile(int fd, void *buf, int size)
{
    DataFile *s = FileOf(fd);
    size_t n;

    if (!s || s->kind == SLOT_CLOSED || size < 0)
        return -1;
    if (s->kind == SLOT_BLOB) {
        n = rr_blob_read(s->blob, (uint64_t)s->pos, buf, (size_t)size);
    } else {
        if (fseek(s->f, (long)s->pos, SEEK_SET) != 0)
            return -1;
        n = fread(buf, 1, (size_t)size, s->f);
    }
    s->pos += (int64_t)n;
    return (int)n;
}

/* @from 0x027974
   Moves the position a file is read at, from its start, from here or from its end; returns it. */
int SeekDataFile(int fd, int offset, int whence)
{
    DataFile *s = FileOf(fd);
    int64_t at;

    if (!s || s->kind == SLOT_CLOSED)
        return -1;
    at = offset + (whence == 1 ? s->pos : whence == 2 ? s->size : 0);
    if (at < 0)
        return -1;
    s->pos = at;
    return (int)at;
}

/* @from 0x02799c
   A file's size in bytes. */
int GetDataFileSize(int fd)
{
    DataFile *s = FileOf(fd);

    return s ? (int)s->size : -1;
}

/* ---- the same without waiting: the work is done at once, its result kept until it is asked for ---- */

static void Keep(int fd, int64_t result)
{
    s_file[fd].pending = true;
    s_file[fd].result = result;
}

/* @from 0x027a28
   Opens a file. */
int OpenDataFileAsync(const char *name, int write, int mode)
{
    int fd = OpenDataFile(name, write, mode);

    if (fd >= 0)
        Keep(fd, fd);
    return fd;
}

/* @from 0x027b14
   Closes a file; its number stays taken until the result is asked for. */
void CloseDataFileAsync(int fd)
{
    DataFile *s = FileOf(fd);

    if (!s)
        return;
    CloseSlot(s);
    s->kind = SLOT_CLOSED;
    Keep(fd, 0);
}

/* @from 0x027b30
   Reads from a file. */
int ReadDataFileAsync(int fd, void *buf, int size)
{
    if (!FileOf(fd))
        return -1;
    Keep(fd, ReadDataFile(fd, buf, size));
    return 0;
}

/* @from 0x027bac
   The result of the last operation: 0 with it in *res, negative when there is none. Mode 0 waits,
   mode 1 only checks; any other is an error. */
int WaitDataFileAsync(int fd, int mode, int64_t *res)
{
    DataFile *s = FileOf(fd);

    if (mode != 0 && mode != 1) {
        fputs("ERROR : Invalid mode\n", stderr);
        return -1;
    }
    if (!s || !s->pending)
        return -1;
    s->pending = false;
    if (res)
        *res = s->result;
    if (s->kind == SLOT_CLOSED)
        s->kind = SLOT_FREE;
    return 0;
}

/* @from 0x027c00
   The data cannot be written to. */
int WriteDataFileUnsupported(int fd, const void *buf, int size)
{
    (void)fd; (void)buf; (void)size;
    fputs("Cannot write!!\n", stderr);
    return -1;
}
