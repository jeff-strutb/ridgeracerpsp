/* Texture area bookkeeping and texture file access (retail 0x024474 to 0x024aec): the list of
   texture ids loaded into each of the three texture areas (one array kept sorted by area, with
   a start and a count per area), the walk over a texture file's headers and the relocation of
   their offsets, and the GE calls that select a loaded texture, with a cache of the last
   palette and texture selected. */

#include <stdlib.h>
#include <string.h>

/* One loaded texture id and the area it went to. */
struct Slot {
    unsigned int area;
    int id;
};

/* The part of the id array that belongs to one area. */
struct Group {
    unsigned int start;
    unsigned int num;
};

/* The 32 byte header of one texture in a texture file. */
struct TexHeader {
    int id;
    unsigned short clutNum;
    unsigned char clutFmt;
    unsigned char levels;
    unsigned short width;
    unsigned short height;
    unsigned char tmode;
    unsigned char format;
    unsigned short flags;
    int clutOfs;
    int clut;
    int image;
    int m28;
};

/* A texture file: a 16 byte header, then the texture headers. */
struct TexFile {
    int m0;
    unsigned short m4;
    unsigned short count;
    int m8;
    int m12;
    struct TexHeader entries[1];
};

/* The texture info record's command list pointers (see TextureInfo.cpp). */
struct CInfo {
    unsigned int clut[8];
    unsigned int head[8];
    unsigned int tex[38];
    int clutList;
    int clutCall;
    int texList;
};

struct Slot *g_areaTextures;
unsigned int g_areaTextureCount;
unsigned int g_areaTextureMax;
struct Group g_textureAreas[3];
int g_lastPaletteList;
int g_lastTextureList;

/* @implements 0x024474 us AllocTextureIds
   WHAT IT DOES: Allocates the id array for n textures and empties every area. Returns 0 if the
   memory cannot be had. */
int AllocTextureIds(int n)
{
    int i;
    g_areaTextures = malloc(n * 8);
    if (!g_areaTextures)
        return 0;
    g_areaTextureMax = n;
    g_areaTextureCount = 0;
    for (i = 0; i < 3; i++) {
        g_textureAreas[i].start = 0;
        g_textureAreas[i].num = 0;
    }
    return 1;
}

/* @implements 0x0244e4 us FreeTextureIds
   WHAT IT DOES: Frees the id array. */
void FreeTextureIds(void)
{
    if (g_areaTextures)
        free(g_areaTextures);
    g_areaTextures = 0;
    g_areaTextureCount = 0;
}

/* @draft 0x02452c us AddAreaTexture
   WHAT IT DOES: Records a texture id at the end of an area's part of the id array, moving the
   later areas up by one. Returns 0 if there is no array, the area is out of range or the array
   is full.
   Remaining: register allocation of the saved high halves (s4/s5 against id in s3) and the store order after the memmove.
   The +4 B is the same dbr pattern as ClearAreaTextures (nmQ): retail leaves the stores before both
   loop branches and fills the slots with `addiu s1,8` from the loop top; here dbr's backward
   scan takes the store. dbr's backward scan stops only at a label or a resource conflict. */
int AddAreaTexture(unsigned int area, int id)
{
    struct Group *g;
    int pos;
    if (!g_areaTextures)
        return 0;
    if (area >= 3)
        return 0;
    if (g_areaTextureCount == g_areaTextureMax)
        return 0;
    g = &g_textureAreas[area];
    pos = g->start + g->num;
    memmove(&g_areaTextures[pos + 1], &g_areaTextures[pos], (g_areaTextureCount - pos) * 8);
    g_areaTextures[pos].area = area;
    g_areaTextures[pos].id = id;
    g_areaTextureCount++;
    g->num++;
    g++;
    for (area = 2 - area; area != 0; area--) {
        g->start++;
        g++;
    }
    return 1;
}

/* @draft 0x02463c us RemoveAreaTexture
   WHAT IT DOES: Removes a texture id from an area's part of the id array, moving the later
   areas down by one.
   Remaining: retail keeps the index in a1 (id moved to t0) and computes next as a copy; three instructions short.
   The third: retail's start-- loop stores before its bnez and fills both branch slots with
   g++ from the loop top (retargeted), where ours puts the stores in the slots. */
void RemoveAreaTexture(unsigned int area, int id)
{
    struct Group *g;
    struct Slot *e;
    unsigned int n, i, next;
    if (!g_areaTextures)
        return;
    if (area >= 3)
        return;
    if (g_areaTextureCount == 0)
        return;
    g = &g_textureAreas[area];
    n = g->num;
    if (n == 0)
        return;
    i = g->start;
    e = &g_areaTextures[i];
    for (; n != 0; n--) {
        if (e->id == id)
            break;
        e++;
        i++;
    }
    if (n == 0)
        return;
    next = i++;
    memmove(&g_areaTextures[next], &g_areaTextures[i], (g_areaTextureCount - i) * 8);
    g->num--;
    g_areaTextureCount--;
    g++;
    for (area = 2 - area; area != 0; area--) {
        g->start--;
        g++;
    }
}

/* @draft 0x024754 us ClearAreaTextures
   WHAT IT DOES: Removes every id of an area from the id array, moving the later areas down.
   Remaining: register and order differences after the memmove. The +4 B is dbr (nmQ):
   retail leaves `sw zero,4(s1)` before `beqz s0` and fills that slot with the loop's
   `addiu s1,8` (from the fall-through), then steals the top `addiu` into the bnez slot;
   here dbr takes the store into the beqz slot. Cause of retail's unmovable store unknown. */
void ClearAreaTextures(unsigned int area)
{
    struct Slot *p = g_areaTextures;
    struct Group *g;
    unsigned int end, n;
    if (!p)
        return;
    if (area >= 3)
        return;
    if (g_areaTextureCount == 0)
        return;
    g = &g_textureAreas[area];
    if (g->num == 0)
        return;
    end = g->start + g->num;
    memmove(&p[g->start], &p[end], (g_areaTextureCount - end) * 8);
    n = g->num;
    g_areaTextureCount -= n;
    g->num = 0;
    g++;
    for (area = 2 - area; area != 0; area--) {
        g->start -= n;
        g++;
    }
}

/* @implements 0x02482c us ClearAllAreas
   WHAT IT DOES: Empties every area of the id array. */
void ClearAllAreas(void)
{
    int i;
    if (g_areaTextures) {
        g_areaTextureCount = 0;
        for (i = 0; i < 3; i++) {
            g_textureAreas[i].start = 0;
            g_textureAreas[i].num = 0;
        }
    }
}

/* @draft 0x02486c us GetAreaTexture
   WHAT IT DOES: Returns the id of texture i of an area, or -1.
   Remaining: retail keeps the result in v1 (li v1,-1 in each slot) and the array in a2. */
int GetAreaTexture(unsigned int area, unsigned int i)
{
    struct Group *g;
    int id = -1;
    if (!g_areaTextures)
        return id;
    if (area >= 3)
        return id;
    g = &g_textureAreas[area];
    if (g_areaTextureCount == 0)
        return id;
    if (i < g->num)
        id = g_areaTextures[g->start + i].id;
    return id;
}

/* @implements 0x0248d0 us AreaTextureCount
   WHAT IT DOES: Returns how many textures an area holds. */
int AreaTextureCount(unsigned int area)
{
    if (!g_areaTextures)
        return 0;
    if (area >= 3)
        return 0;
    if (g_areaTextureCount == 0)
        return 0;
    return g_textureAreas[area].num;
}

/* @implements 0x024918 us TextureFileHeader
   WHAT IT DOES: Returns a texture file's header (the file itself). */
struct TexFile *TextureFileHeader(void *file)
{
    return file;
}

/* @implements 0x024920 us TextureFileEntry
   WHAT IT DOES: Returns the header of texture i of a texture file. */
struct TexHeader *TextureFileEntry(void *file, int i)
{
    return &((struct TexFile *)file)->entries[i];
}

/* A texture header as the relocation sees it. */
struct H024 {
    int id;
    unsigned short n4;
    unsigned char type6;
    char pad7[7];
    unsigned short flags;
    int p16;
    int p20;
    int p24;
};

/* @implements 0x024930 us RelocateTextureHeader
   (also transcribed in the control set)
   WHAT IT DOES: Relocates a texture header once: turns its palette and pixel offsets into
   addresses, and its palette size from colours into 8 or 16 colour blocks. */
void RelocateTextureHeader(struct H024 *h)
{
    unsigned short fl = h->flags;
    if (fl & 1)
        return;
    if (h->p16) {
        if (h->type6 == 3)
            h->n4 = (h->n4 + 7) >> 3;
        else
            h->n4 = (h->n4 + 15) >> 4;
        h->p20 = h->p16 = h->p16 + (int)h;
    }
    if (h->p24)
        h->p24 += (int)h;
    h->flags = fl | 1;
}

/* @draft 0x0249a0 us WriteTextureSelect
   WHAT IT DOES: Writes into a display list the GE calls of a texture's palette load list and
   select list (base, then call, for each one it has). Returns the new end of the list.
   Remaining: retail rematerialises 0x10000000 and 0x0a000000 per block (only the 0xffffff mask is shared); here both stay in registers. nmQ: an inline put(p, a) helper called twice gives retail's
   `move t0,a0` copy of info but still shares the constants and copies p (34 words), reverted. */
unsigned int *WriteTextureSelect(struct CInfo *info, unsigned int *p)
{
    int a = info->clutCall;
    unsigned int base = ((a >> 24) & 0xf) << 16 | 0x10000000;
    unsigned int call = (a & 0xffffff) | 0x0a000000;
    if (a) {
        *p++ = base;
        *p++ = call;
    }
    a = info->texList;
    base = ((a >> 24) & 0xf) << 16 | 0x10000000;
    call = (a & 0xffffff) | 0x0a000000;
    if (a) {
        *p++ = base;
        *p++ = call;
    }
    return p;
}

/* @implements 0x024a28 us ForgetLastTexture
   WHAT IT DOES: Forgets the last palette and texture selected. */
void ForgetLastTexture(void)
{
    g_lastPaletteList = 0;
    g_lastTextureList = 0;
}

/* @draft 0x024a3c us WriteTextureSelectCached
   WHAT IT DOES: Like WriteTextureSelect, but skips the palette or select list call when it is the one
   selected last. Returns the new end of the list.
   Remaining: same constant sharing difference as WriteTextureSelect, and the cache compare is scheduled earlier in retail.
   nmQ: here sched1's interblock pass speculates the base/call arithmetic above `beqz a`
   (retail computes it after the test, constants per block). -fno-sched-interblock for the
   file gives retail's size (176) but still 43 words and loses three EXACT; not the answer. */
unsigned int *WriteTextureSelectCached(struct CInfo *info, unsigned int *p)
{
    int a = info->clutCall;
    if (a) {
        unsigned int base = ((a >> 24) & 0xf) << 16 | 0x10000000;
        unsigned int call = (a & 0xffffff) | 0x0a000000;
        if (g_lastPaletteList != a) {
            g_lastPaletteList = a;
            *p++ = base;
            *p++ = call;
        }
    }
    a = info->texList;
    if (a) {
        unsigned int base = ((a >> 24) & 0xf) << 16 | 0x10000000;
        unsigned int call = (a & 0xffffff) | 0x0a000000;
        if (g_lastTextureList != a) {
            g_lastTextureList = a;
            *p++ = base;
            *p++ = call;
        }
    }
    return p;
}
