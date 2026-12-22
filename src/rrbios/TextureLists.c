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
    unsigned int *clutCall;
    unsigned int *texList;
};

struct Slot *g_areaTextures;
unsigned int g_areaTextureCount;
unsigned int g_areaTextureMax;
struct Group g_textureAreas[3];
unsigned int *g_lastPaletteList;
unsigned int *g_lastTextureList;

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

/* @implements 0x02452c us AddAreaTexture
   WHAT IT DOES: Records a texture id at the end of an area's part of the id array, moving the
   later areas up by one. Returns 0 if there is no array, the area is out of range or the array
   is full. */
int AddAreaTexture(unsigned int area, int id)
{
    struct Group *g;
    struct Slot *e;
    int pos, next, n;
    if (!g_areaTextures)
        return 0;
    if (area >= 3)
        return 0;
    if (g_areaTextureCount == g_areaTextureMax)
        return 0;
    g = &g_textureAreas[area];
    pos = g->start + g->num;
    next = pos + 1;
    n = g_areaTextureCount - pos;
    memmove(&g_areaTextures[next], &g_areaTextures[pos], n * 8);
    e = &g_areaTextures[pos];
    e->area = area;
    e->id = id;
    g_areaTextureCount++;
    g->num++;
    g++;
    for (area = 2 - area; area != 0; area--) {
        g->start++;
        g++;
    }
    return 1;
}

/* @implements 0x02463c us RemoveAreaTexture
   WHAT IT DOES: Removes a texture id from an area's part of the id array, moving the later
   areas down by one. */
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
    n = g_areaTextureCount - i;
    n *= sizeof(struct Slot);
    memmove(&g_areaTextures[next], &g_areaTextures[i], n);
    g->num--;
    g_areaTextureCount--;
    g++;
    for (area = 2 - area; area != 0; area--) {
        g->start--;
        g++;
    }
}

/* @implements 0x024754 us ClearAreaTextures
   WHAT IT DOES: Removes every id of an area from the id array, moving the later areas down. */
void ClearAreaTextures(unsigned int area)
{
    struct Group *g;
    unsigned int end, n;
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
    end = g->start + n;
    n = g_areaTextureCount - end;
    memmove(&g_areaTextures[g->start], &g_areaTextures[end], n * 8);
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

/* @implements 0x02486c us GetAreaTexture
   WHAT IT DOES: Returns the id of texture i of an area, or -1.
   HOW: the -1 is a variable: a written `return -1` makes gcc guess the branches to it as not
   taken, and it then moves the address of the area ahead of the test of the area. */
int GetAreaTexture(unsigned int area, unsigned int i)
{
    int none = -1;
    struct Group *g;
    if (!g_areaTextures)
        return none;
    if (area >= 3)
        return none;
    if (g_areaTextureCount == 0)
        return none;
    g = &g_textureAreas[area];
    if (i < g->num)
        return g_areaTextures[g->start + i].id;
    return none;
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

/* @implements 0x0249a0 us WriteTextureSelect
   WHAT IT DOES: Writes into a display list the GE calls of a texture's palette load list and
   select list (base, then call, for each one it has). Returns the new end of the list.
   HOW: the lists are pointers, which gcc takes as probably not null. */
unsigned int *WriteTextureSelect(struct CInfo *info, unsigned int *p)
{
    unsigned int *list = info->clutCall;
    if (list) {
        *p++ = (((int)list >> 24) & 0xf) << 16 | 0x10000000;
        *p++ = ((int)list & 0xffffff) | 0x0a000000;
    }
    list = info->texList;
    if (list) {
        *p++ = (((int)list >> 24) & 0xf) << 16 | 0x10000000;
        *p++ = ((int)list & 0xffffff) | 0x0a000000;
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

/* @implements 0x024a3c us WriteTextureSelectCached
   WHAT IT DOES: Like WriteTextureSelect, but skips the palette or select list call when it is the one
   selected last. Returns the new end of the list.
   HOW: list, base and call are one variable each for both lists. */
unsigned int *WriteTextureSelectCached(struct CInfo *info, unsigned int *p)
{
    unsigned int *list = info->clutCall;
    unsigned int base, call;
    if (list) {
        if (g_lastPaletteList != list) {
            g_lastPaletteList = list;
            base = (((int)list >> 24) & 0xf) << 16 | 0x10000000;
            *p++ = base;
            call = ((int)list & 0xffffff) | 0x0a000000;
            *p++ = call;
        }
    }
    list = info->texList;
    if (list) {
        if (g_lastTextureList != list) {
            g_lastTextureList = list;
            base = (((int)list >> 24) & 0xf) << 16 | 0x10000000;
            *p++ = base;
            call = ((int)list & 0xffffff) | 0x0a000000;
            *p++ = call;
        }
    }
    return p;
}
