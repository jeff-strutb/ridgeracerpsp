/* zip.c: writes the .ipa and the .apk, both zip files. The game's data is stored as it is, for the game maps it
 * from there, and what was compressed before is copied compressed: nothing here compresses. */
#include <stdlib.h>
#include <string.h>
#include "rb_int.h"

enum { LOCAL = 30, CENTRAL = 46, END = 22, PART = 4 << 20, PAGE = 16384 };
enum { DOS_DATE = (2006 - 1980) << 9 | 2 << 5 | 14 };
enum { EXTRA_ALIGN = 0xd935 };          /* Android's own: the alignment, and padding behind it */

struct rb_zip {
    FILE *f;
    rb_run *run;
    uint64_t at;
    uint8_t *list, *buf;
    size_t list_size, list_cap;
    uint32_t count;
};

typedef struct Entry {
    const char *name;
    size_t name_size;
    uint32_t method, crc, packed, size, attributes, made_by;
} Entry;

static uint32_t get(const uint8_t *p, int n)
{
    uint32_t v = 0;
    while (n--)
        v = v << 8 | p[n];
    return v;
}

static void set(uint8_t *p, int n, uint64_t v)
{
    for (int i = 0; i < n; i++)
        p[i] = (uint8_t)(v >> 8 * i);
}

/* CRC-32, eight bytes at a time */
static uint32_t crc32_of(uint32_t crc, const uint8_t *p, size_t n)
{
    static uint32_t t[8][256];
    if (!t[0][1]) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++)
                c = c >> 1 ^ (c & 1 ? 0xedb88320u : 0);
            t[0][i] = c;
        }
        for (int j = 1; j < 8; j++)
            for (int i = 0; i < 256; i++)
                t[j][i] = t[j - 1][i] >> 8 ^ t[0][t[j - 1][i] & 255];
    }
    crc = ~crc;
    for (; n >= 8; n -= 8, p += 8) {
        uint32_t a = crc ^ get(p, 4), b = get(p + 4, 4);
        crc = t[7][a & 255] ^ t[6][a >> 8 & 255] ^ t[5][a >> 16 & 255] ^ t[4][a >> 24]
            ^ t[3][b & 255] ^ t[2][b >> 8 & 255] ^ t[1][b >> 16 & 255] ^ t[0][b >> 24];
    }
    while (n--)
        crc = crc >> 8 ^ t[0][(crc ^ *p++) & 255];
    return ~crc;
}

static int fail(rb_zip *z, const char *what)
{
    rb_err(z->run->err, z->run->errlen, "%s", what);
    return 0;
}

static int out(rb_zip *z, const void *p, size_t n)
{
    if (z->at + n > 0xffffffffull)
        return fail(z, "the package would be larger than the 4 GB it may have");
    if (fwrite(p, 1, n, z->f) != n)
        return fail(z, "the package cannot be written: is the disk full?");
    z->at += n;
    return 1;
}

rb_zip *rb_zip_new(const char *path, rb_run *run)
{
    rb_zip *z = calloc(1, sizeof *z);
    if (!z || !(z->buf = malloc(PART)) || !(z->f = rb_fopen(path, "w+b"))) {
        rb_err(run->err, run->errlen, "%s cannot be written", path);
        if (z)
            free(z->buf);
        free(z);
        return NULL;
    }
    z->run = run;
    return z;
}

void rb_zip_drop(rb_zip *z)
{
    if (!z)
        return;
    if (z->f)
        fclose(z->f);
    free(z->list);
    free(z->buf);
    free(z);
}

/* the entry's head, and its line in the list; returns where the head is */
static int begin(rb_zip *z, const Entry *e, uint32_t align, uint64_t *head_at)
{
    static const uint8_t zeros[PAGE];
    uint8_t head[LOCAL] = { 'P', 'K', 3, 4 }, extra[6], *l;
    uint32_t pad = 0, extra_size = 0;

    *head_at = z->at;
    if (align > 1) {
        pad = (uint32_t)(-(z->at + LOCAL + e->name_size + sizeof extra) & (align - 1));
        extra_size = (uint32_t)sizeof extra + pad;
        set(extra, 2, EXTRA_ALIGN);
        set(extra + 2, 2, 2 + pad);
        set(extra + 4, 2, align);
    }
    set(head + 4, 2, e->method ? 20 : 10);
    set(head + 8, 2, e->method);
    set(head + 12, 2, DOS_DATE);
    set(head + 14, 4, e->crc);
    set(head + 18, 4, e->packed);
    set(head + 22, 4, e->size);
    set(head + 26, 2, e->name_size);
    set(head + 28, 2, extra_size);

    if (z->list_size + CENTRAL + e->name_size > z->list_cap) {
        z->list_cap = (z->list_size + CENTRAL + e->name_size) * 2;
        l = realloc(z->list, z->list_cap);
        if (!l)
            return fail(z, "out of memory");
        z->list = l;
    }
    l = z->list + z->list_size;
    memset(l, 0, CENTRAL);
    memcpy(l, "PK\1\2", 4);
    set(l + 4, 2, e->made_by);
    memcpy(l + 6, head + 4, 26 - 4 + 2);                /* from the version to the name's length: the same */
    set(l + 38, 4, e->attributes);
    set(l + 42, 4, z->at);
    memcpy(l + CENTRAL, e->name, e->name_size);
    z->list_size += CENTRAL + e->name_size;
    z->count++;
    return out(z, head, sizeof head) && out(z, e->name, e->name_size)
        && (!extra_size || (out(z, extra, sizeof extra) && out(z, zeros, pad)));
}

static Entry stored(const char *name, uint64_t size, int exec)
{
    return (Entry){ .name = name, .name_size = strlen(name), .packed = (uint32_t)size, .size = (uint32_t)size,
                    .attributes = (exec ? 0100755u : 0100644u) << 16, .made_by = 3 << 8 | 20 };
}

int rb_zip_add_mem(rb_zip *z, const char *name, const void *p, size_t n, uint32_t align)
{
    Entry e = stored(name, n, 0);
    uint64_t head;
    e.crc = crc32_of(0, p, n);
    return begin(z, &e, align, &head) && out(z, p, n);
}

int rb_zip_add(rb_zip *z, const char *name, const char *path, int exec, uint32_t align)
{
    uint64_t size = rb_file_size(path), left = size, head;
    size_t line = z->list_size;
    Entry e = stored(name, size, exec);
    FILE *in;
    uint8_t crc[4];
    int ok;

    if (size > 0xffffffffull)
        return fail(z, "the package would be larger than the 4 GB it may have");
    if (!(in = rb_fopen(path, "rb"))) {
        rb_err(z->run->err, z->run->errlen, "%s cannot be read", path);
        return 0;
    }
    ok = begin(z, &e, align, &head);
    while (ok && left) {
        size_t n = left < PART ? (size_t)left : PART;
        ok = !rb_cancelled(z->run);
        if (ok && fread(z->buf, 1, n, in) != n) {
            rb_err(z->run->err, z->run->errlen, "%s cannot be read", path);
            ok = 0;
        }
        ok = ok && out(z, z->buf, n);
        e.crc = crc32_of(e.crc, z->buf, n);
        left -= n;
        if (size > PART * 4)                            /* (only the data takes a while) */
            rb_say(z->run, (double)(size - left) / (double)size, NULL);
    }
    fclose(in);
    if (!ok)
        return 0;
    set(crc, 4, e.crc);
    memcpy(z->list + line + 16, crc, 4);
    if (!rb_seek(z->f, head + 14) || fwrite(crc, 1, 4, z->f) != 4 || !rb_seek(z->f, z->at))
        return fail(z, "the package cannot be written: is the disk full?");
    return 1;
}

/* the list of a zip: malloc'd, with how many entries it has; NULL when the file is none */
static uint8_t *read_list(FILE *f, uint64_t size, size_t *list_size, uint32_t *count)
{
    uint8_t end[END], *list;
    uint32_t n, at;

    if (size < END || !rb_seek(f, size - END) || fread(end, 1, END, f) != END || memcmp(end, "PK\5\6", 4) != 0)
        return NULL;                                    /* (one with a comment is none of ours) */
    *count = get(end + 10, 2);
    n = get(end + 12, 4);
    at = get(end + 16, 4);
    if ((uint64_t)at + n > size || !rb_seek(f, at) || !(list = malloc((size_t)n + 1)))
        return NULL;
    if (fread(list, 1, n, f) != n) {
        free(list);
        return NULL;
    }
    *list_size = n;
    return list;
}

/* the entry at an offset of the list, whose length it returns; 0: there is none */
static size_t read_entry(const uint8_t *list, size_t size, size_t at, Entry *e, uint32_t *head)
{
    const uint8_t *l = list + at;
    size_t n;
    if (size - at < CENTRAL || memcmp(l, "PK\1\2", 4) != 0)
        return 0;
    n = CENTRAL + (size_t)get(l + 28, 2) + get(l + 30, 2) + get(l + 32, 2);
    if (n > size - at)
        return 0;
    *e = (Entry){ (const char *)l + CENTRAL, get(l + 28, 2), get(l + 10, 2), get(l + 16, 4), get(l + 20, 4),
                  get(l + 24, 4), get(l + 38, 4), get(l + 4, 2) };
    *head = get(l + 42, 4);
    return n;
}

int rb_zip_add_zip(rb_zip *z, const char *path)
{
    FILE *in = rb_fopen(path, "rb");
    size_t size = 0, at = 0, step;
    uint32_t count = 0, head;
    uint8_t *list = in ? read_list(in, rb_file_size(path), &size, &count) : NULL, local[LOCAL];
    int ok = list != NULL;

    for (uint32_t i = 0; ok && i < count; i++, at += step) {
        Entry e;
        uint64_t where;
        step = read_entry(list, size, at, &e, &head);
        ok = step && rb_seek(in, head) && fread(local, 1, LOCAL, in) == LOCAL
          && rb_seek(in, (uint64_t)head + LOCAL + get(local + 26, 2) + get(local + 28, 2));
        if (!ok)
            break;
        int program = e.name_size > 3 && !memcmp(e.name + e.name_size - 3, ".so", 3);
        if (!begin(z, &e, e.method ? 0 : program ? PAGE : 4, &where)) {
            free(list);
            fclose(in);
            return 0;
        }
        for (uint32_t left = e.packed; ok && left;) {
            size_t n = left < PART ? left : PART;
            ok = fread(z->buf, 1, n, in) == n;
            if (ok && !out(z, z->buf, n)) {
                free(list);
                fclose(in);
                return 0;
            }
            left -= (uint32_t)n;
        }
    }
    free(list);
    if (in)
        fclose(in);
    return ok ? 1 : fail(z, "the builder's copy of the Android game is damaged; download the builder again");
}

int rb_zip_finish(rb_zip *z, const rb_key *key)
{
    uint8_t end[END] = { 'P', 'K', 5, 6 }, *block = NULL;
    size_t block_size = 0;
    int ok = 1;

    set(end + 8, 2, z->count);
    set(end + 10, 2, z->count);
    set(end + 12, 4, z->list_size);
    set(end + 16, 4, z->at);
    if (key) {
        block = rb_apk_block(z->f, z->at, z->list, z->list_size, end, END, key, &block_size, z->run);
        ok = block && rb_seek(z->f, z->at) && out(z, block, block_size);
        free(block);
        set(end + 16, 4, z->at);
    }
    ok = ok && out(z, z->list, z->list_size) && out(z, end, END);
    if (fclose(z->f) != 0 && ok)
        ok = fail(z, "the package cannot be written: is the disk full?");
    z->f = NULL;
    rb_zip_drop(z);
    return ok;
}

int rb_zip_has(const char *path, const char *name)
{
    FILE *f = rb_fopen(path, "rb");
    size_t size = 0, at = 0, step, n = strlen(name);
    uint32_t count = 0, head;
    uint8_t *list = f ? read_list(f, rb_file_size(path), &size, &count) : NULL;
    int found = 0;

    for (uint32_t i = 0; list && !found && i < count; i++, at += step) {
        Entry e;
        if (!(step = read_entry(list, size, at, &e, &head)))
            break;
        found = e.name_size == n && !memcmp(e.name, name, n);
    }
    free(list);
    if (f)
        fclose(f);
    return found;
}
