/* pack.c: rrdata.bin at run time. The converted files are mapped privately; a body's pointers are
   set the first time the body is asked for. Blobs and clones are read with positioned reads, so a
   clone always has the content of the disc, whatever the game wrote to the mapping. */
#if !defined(_WIN32)
#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64
#endif
#include "rr/rr_pack.h"
#include "rr/rr_gfx.h"
#include "host/host.h"
#include "os/pack_format.h"
#include "os/tables_format.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif
#endif

static struct {
    int is_open;
    uint64_t at;                /* where the data starts in the opened file */
#if defined(_WIN32)
    HANDLE file, mapping;
#else
    int fd;
#endif
    uint64_t size;              /* of the file */
    uint8_t *base;              /* the mapped part */
    PackHeader head;
    PackEntry *entries;
    PackBody *bodies;
    PackBlob *blobs;
    uint32_t *relocs;
    char *strings;
    RrPackPackage *packages;
    RrPackFile *files;
    uint8_t *ready;             /* a flag per body: its pointers are set */
} s_pack;

static char s_error[1024];

static int fail(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s_error, sizeof s_error, fmt, ap);
    va_end(ap);
    rr_pack_close();
    return 0;
}

const char *rr_pack_error(void)
{
    return s_error;
}

/* ---- the operating system's part: open, map the start, read at a position, find the program ---- */

#if defined(_WIN32)

static int open_file(const char *path)
{
    wchar_t w[2048];
    LARGE_INTEGER size;
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, w, 2048))
        return 0;
    s_pack.file = CreateFileW(w, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (s_pack.file == INVALID_HANDLE_VALUE)
        return 0;
    if (!GetFileSizeEx(s_pack.file, &size)) {
        CloseHandle(s_pack.file);
        return 0;
    }
    s_pack.size = (uint64_t)size.QuadPart;
    s_pack.is_open = 1;
    return 1;
}

static int map_start(uint64_t size)
{
    s_pack.mapping = CreateFileMappingW(s_pack.file, NULL, PAGE_WRITECOPY, (DWORD)(size >> 32),
                                        (DWORD)size, NULL);
    if (s_pack.mapping)
        s_pack.base = MapViewOfFile(s_pack.mapping, FILE_MAP_COPY, 0, 0, (SIZE_T)size);
    return s_pack.base != NULL;
}

static void close_file(void)
{
    if (s_pack.base)
        UnmapViewOfFile(s_pack.base);
    if (s_pack.mapping)
        CloseHandle(s_pack.mapping);
    if (s_pack.is_open)
        CloseHandle(s_pack.file);
}

static size_t read_at(uint64_t offset, void *buf, size_t size)
{
    size_t done = 0;
    while (done < size) {
        OVERLAPPED at;
        DWORD want = size - done > 0x40000000u ? 0x40000000u : (DWORD)(size - done), got = 0;
        memset(&at, 0, sizeof at);
        at.Offset = (DWORD)(offset + done);
        at.OffsetHigh = (DWORD)((offset + done) >> 32);
        if (!ReadFile(s_pack.file, (char *)buf + done, want, &got, &at) || got == 0)
            break;
        done += got;
    }
    return done;
}

/* The folder of the program, with a separator at its end. */
static int program_dir(char *out, size_t size)
{
    wchar_t w[2048];
    DWORD n = GetModuleFileNameW(NULL, w, 2048);
    if (n == 0 || n >= 2048)
        return 0;
    while (n && w[n - 1] != L'\\' && w[n - 1] != L'/')
        n--;
    w[n] = 0;
    return WideCharToMultiByte(CP_UTF8, 0, w, -1, out, (int)size, NULL, NULL) > 0;
}

#else

static int open_file(const char *path)
{
    struct stat st;
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return 0;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
        close(fd);
        return 0;
    }
    s_pack.fd = fd;
    s_pack.size = (uint64_t)st.st_size;
    s_pack.is_open = 1;
    return 1;
}

/* where in its page the file starts: not 0 inside an Android package */
static uint64_t page_part(void) { return s_pack.at & (uint64_t)(sysconf(_SC_PAGESIZE) - 1); }

static int map_start(uint64_t size)
{
    uint64_t in = page_part();
    char *p = mmap(NULL, (size_t)(in + size), PROT_READ | PROT_WRITE, MAP_PRIVATE, s_pack.fd, (off_t)(s_pack.at - in));
    if (p == MAP_FAILED)
        return 0;
    s_pack.base = (void *)(p + in);
    return 1;
}

static void close_file(void)
{
    if (s_pack.base)
        munmap((char *)s_pack.base - page_part(), (size_t)(page_part() + s_pack.head.mapped));
    if (s_pack.is_open)
        close(s_pack.fd);
}

static size_t read_at(uint64_t offset, void *buf, size_t size)
{
    size_t done = 0;
    while (done < size) {
        size_t want = size - done > 0x40000000u ? 0x40000000u : size - done;
        ssize_t got = pread(s_pack.fd, (char *)buf + done, want, (off_t)(s_pack.at + offset + done));
        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0)
            break;
        done += (size_t)got;
    }
    return done;
}

static int program_dir(char *out, size_t size)
{
    char *slash;
#if defined(__APPLE__)
    char raw[2048];
    char real[PATH_MAX];
    uint32_t n = sizeof raw;
    if (_NSGetExecutablePath(raw, &n) != 0)
        return 0;
    snprintf(out, size, "%s", realpath(raw, real) ? real : raw);
#else
    ssize_t n = readlink("/proc/self/exe", out, size - 1);
    if (n <= 0)
        return 0;
    out[n] = 0;
#endif
    slash = strrchr(out, '/');
    if (!slash)
        return 0;
    slash[1] = 0;
    return 1;
}

#endif

/* ---- opening ---- */

static int find_and_open(const char *path)
{
    static const char *const beside[] = {
        "rrdata.bin", "../Resources/rrdata.bin", "../share/ridgeracer/rrdata.bin", "../rrdata.bin",
    };
    char dir[2048], full[2304];
    const char *env;

    if (path)
        return open_file(path) ? 1 : fail("%s cannot be opened", path);
    env = getenv("RR_DATA");
    if (env && *env)
        return open_file(env) ? 1 : fail("RR_DATA names %s, which cannot be opened", env);
#ifdef __ANDROID__
    {
        int64_t at, size;
        int fd = host_data_open(&at, &size);
        if (fd < 0)
            return fail("rrdata.bin is not in the app");
        s_pack.fd = fd;
        s_pack.at = (uint64_t)at;
        s_pack.size = (uint64_t)size;
        s_pack.is_open = 1;
        return 1;
    }
#endif
    if (program_dir(dir, sizeof dir)) {
        for (int i = 0; i < RR_COUNT(beside); i++) {
            snprintf(full, sizeof full, "%s%s", dir, beside[i]);
            if (open_file(full))
                return 1;
        }
    }
    if (open_file("rrdata.bin"))
        return 1;
    return fail("rrdata.bin was not found beside the program; build it from your disc with rrconvert");
}

/* Reads a table of n records into memory; NULL when it does not lie in the file. */
static void *read_table(uint64_t offset, uint64_t n, uint64_t record)
{
    void *p;
    if (offset > s_pack.size || n > (s_pack.size - offset) / record)
        return NULL;
    p = calloc((size_t)n + 1, (size_t)record);
    if (p && read_at(offset, p, (size_t)(n * record)) != n * record) {
        free(p);
        return NULL;
    }
    return p;
}

/* Whether every body, relocation, blob and name lies where it may. */
static int tables_ok(const PackPackage *packages)
{
    const PackHeader *h = &s_pack.head;
    for (uint32_t i = 0; i < h->packages; i++) {
        const PackPackage *p = &packages[i];
        if (p->name >= h->strings_size || p->first < 0 || p->last < p->first
            || (uint32_t)p->last > h->files)
            return 0;
    }
    for (uint32_t i = 0; i < h->files; i++) {
        const PackEntry *e = &s_pack.entries[i];
        if (e->package >= h->strings_size || e->name >= h->strings_size
            || (e->body != PACK_NO_BODY && e->body >= h->bodies))
            return 0;
    }
    for (uint32_t i = 0; i < h->bodies; i++) {
        const PackBody *b = &s_pack.bodies[i];
        if (b->offset > h->mapped || b->size > h->mapped - b->offset || b->root > b->size
            || b->reloc_first > h->reloc_count || b->reloc_count > h->reloc_count - b->reloc_first)
            return 0;
        for (uint64_t r = 0; r < b->reloc_count; r++)
            if ((uint64_t)s_pack.relocs[b->reloc_first + r] + 8 > b->size)
                return 0;
    }
    for (uint32_t i = 0; i < h->blobs; i++) {
        const PackBlob *b = &s_pack.blobs[i];
        if (b->name >= h->strings_size || b->offset > h->size || b->size > h->size - b->offset)
            return 0;
    }
    return 1;
}

int rr_pack_open(const char *path)
{
    PackHeader *h = &s_pack.head;
    PackPackage *packages;
    int ok;

    if (s_pack.base)
        return 1;
    s_error[0] = 0;
    if (!find_and_open(path))
        return 0;
    if (read_at(0, h, sizeof *h) != sizeof *h || memcmp(h->magic, PACK_MAGIC, 8) != 0)
        return fail("rrdata.bin is not the game's data file");
    if (h->complete != 1 || h->size != s_pack.size || h->mapped > h->size)
        return fail("rrdata.bin is incomplete; build it again");
    if (h->version != PACK_VERSION || h->layout != PACK_LAYOUT)
        return fail("rrdata.bin was built for another version of the game; build it again");
    packages = read_table(h->package_table, h->packages, sizeof *packages);
    s_pack.entries = read_table(h->file_table, h->files, sizeof *s_pack.entries);
    s_pack.bodies = read_table(h->body_table, h->bodies, sizeof *s_pack.bodies);
    s_pack.blobs = read_table(h->blob_table, h->blobs, sizeof *s_pack.blobs);
    s_pack.relocs = read_table(h->relocs, h->reloc_count, 4);
    s_pack.strings = read_table(h->strings, h->strings_size, 1);
    s_pack.packages = calloc(h->packages + 1u, sizeof *s_pack.packages);
    s_pack.files = calloc(h->files + 1u, sizeof *s_pack.files);
    s_pack.ready = calloc(h->bodies + 1u, 1);
    ok = packages && s_pack.entries && s_pack.bodies && s_pack.blobs && s_pack.relocs && s_pack.strings
      && s_pack.packages && s_pack.files && s_pack.ready && tables_ok(packages);
    if (!ok) {
        free(packages);
        return fail("rrdata.bin is damaged; build it again");
    }
    for (uint32_t i = 0; i < h->packages; i++) {
        s_pack.packages[i].name = s_pack.strings + packages[i].name;
        s_pack.packages[i].first = packages[i].first;
        s_pack.packages[i].last = packages[i].last;
    }
    free(packages);
    for (uint32_t i = 0; i < h->files; i++) {
        const PackEntry *e = &s_pack.entries[i];
        RrPackFile *f = &s_pack.files[i];
        f->package = s_pack.strings + e->package;
        f->name = s_pack.strings + e->name;
        f->kind = e->kind;
        f->disc_size = e->disc_size;
        f->size = e->body == PACK_NO_BODY ? 0 : s_pack.bodies[e->body].size;
    }
    if (!map_start(h->mapped))
        return fail("rrdata.bin cannot be mapped into memory");
    if (!rr_tables_load())
        return fail("rrdata.bin was built for another version of the game; build it again");
    return 1;
}

void rr_pack_close(void)
{
    close_file();
    free(s_pack.entries);
    free(s_pack.bodies);
    free(s_pack.blobs);
    free(s_pack.relocs);
    free(s_pack.strings);
    free(s_pack.packages);
    free(s_pack.files);
    free(s_pack.ready);
    memset(&s_pack, 0, sizeof s_pack);
}

/* ---- the directory ---- */

int rr_pack_package_count(void)
{
    return (int)s_pack.head.packages;
}

int rr_pack_file_count(void)
{
    return (int)s_pack.head.files;
}

const RrPackPackage *rr_pack_package(int package)
{
    return package >= 0 && package < rr_pack_package_count() ? &s_pack.packages[package] : NULL;
}

const RrPackFile *rr_pack_file(int file)
{
    return file >= 0 && file < rr_pack_file_count() ? &s_pack.files[file] : NULL;
}

int rr_pack_find_package(const char *package)
{
    int n = rr_pack_package_count();
    for (int i = 0; i < n; i++)
        if (strcmp(s_pack.packages[i].name, package) == 0)
            return i;
    return -1;
}

int rr_pack_find(const char *package, const char *name)
{
    int first = 0, last = rr_pack_file_count();
    if (package) {
        int p = rr_pack_find_package(package);
        if (p < 0)
            return -1;
        first = s_pack.packages[p].first;
        last = s_pack.packages[p].last;
    }
    for (int i = first; i < last; i++)
        if (strcmp(s_pack.files[i].name, name) == 0)
            return i;
    return -1;
}

/* ---- files ---- */

static const PackBody *body_of(int file)
{
    if (file < 0 || file >= rr_pack_file_count() || s_pack.entries[file].body == PACK_NO_BODY)
        return NULL;
    return &s_pack.bodies[s_pack.entries[file].body];
}

/* Turns the offsets in a body that lies at at into pointers. */
static void relocate(const PackBody *b, uint8_t *at)
{
    const uint32_t *r = s_pack.relocs + b->reloc_first;
    for (uint64_t i = 0; i < b->reloc_count; i++) {
        uint64_t offset;
        void *p;
        memcpy(&offset, at + r[i], 8);
        p = at + offset;
        memcpy(at + r[i], &p, sizeof p);
    }
}

void *rr_pack_data(int file)
{
    const PackBody *b = body_of(file);
    uint8_t *at;
    if (!b)
        return NULL;
    at = s_pack.base + b->offset;
    if (!s_pack.ready[b - s_pack.bodies]) {
        s_pack.ready[b - s_pack.bodies] = 1;
        relocate(b, at);
    }
    return at + b->root;
}

void *rr_pack_get(const char *package, const char *name)
{
    return rr_pack_data(rr_pack_find(package, name));
}

/* The clones in use: a clone's root is not where its memory starts. */
typedef struct CloneHead {
    struct CloneHead *next;
    void *memory;
    void *root;
} CloneHead;

static CloneHead *s_clones;

void *rr_pack_clone(int file)
{
    const PackBody *b = body_of(file);
    uint8_t *memory, *at;
    CloneHead *c;
    if (!b)
        return NULL;
    memory = malloc((size_t)b->size + PACK_ALIGN);
    c = malloc(sizeof *c);
    if (!memory || !c)
        goto none;
    at = (uint8_t *)(((uintptr_t)memory + PACK_ALIGN - 1) & ~(uintptr_t)(PACK_ALIGN - 1));
    if (read_at(b->offset, at, (size_t)b->size) != b->size)
        goto none;
    relocate(b, at);
    c->memory = memory;
    c->root = at + b->root;
    c->next = s_clones;
    s_clones = c;
    return c->root;
none:
    free(memory);
    free(c);
    return NULL;
}

void rr_pack_clone_free(void *root)
{
    for (CloneHead **at = &s_clones; *at; at = &(*at)->next) {
        CloneHead *c = *at;
        if (c->root == root) {
            *at = c->next;
            free(c->memory);
            free(c);
            return;
        }
    }
}

int rr_pack_owns(const void *p)
{
    uintptr_t a = (uintptr_t)p, base = (uintptr_t)s_pack.base;
    return s_pack.base && a >= base && a - base < s_pack.head.mapped;
}

/* ---- blobs ---- */

int rr_blob_count(void)
{
    return (int)s_pack.head.blobs;
}

int rr_blob_find(const char *name)
{
    int n = rr_blob_count();
    for (int i = 0; i < n; i++)
        if (strcmp(s_pack.strings + s_pack.blobs[i].name, name) == 0)
            return i;
    return -1;
}

const char *rr_blob_name(int blob)
{
    return blob >= 0 && blob < rr_blob_count() ? s_pack.strings + s_pack.blobs[blob].name : NULL;
}

uint64_t rr_blob_size(int blob)
{
    return blob >= 0 && blob < rr_blob_count() ? s_pack.blobs[blob].size : 0;
}

size_t rr_blob_read(int blob, uint64_t offset, void *buf, size_t size)
{
    const PackBlob *b;
    if (blob < 0 || blob >= rr_blob_count())
        return 0;
    b = &s_pack.blobs[blob];
    if (offset >= b->size)
        return 0;
    if (size > b->size - offset)
        size = (size_t)(b->size - offset);
    return read_at(b->offset + offset, buf, size);
}
