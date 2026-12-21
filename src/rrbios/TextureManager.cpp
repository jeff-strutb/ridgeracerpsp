/* The texture manager front end (retail 0x022c30 to 0x023340): carves video memory into a
   palette area and three texture areas, loads the textures of a texture file into an area
   (each one entered in the texture info store under its id, its pixels and palette copied to
   video memory and its GE command lists built), and drops them again by file, by id or by
   area. */

extern "C" {
void *sceGeEdramGetAddr(void);
}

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
    unsigned int clut;
    unsigned int image;
    int m28;
};

/* A texture file: a 16 byte header with the texture count, then the texture headers. */
struct TexFile {
    int m0;
    unsigned short m4;
    unsigned short count;
    int m8;
    int m12;
};

namespace RRBios {
namespace TextureManager {
class CInfo {
public:
    unsigned int clut[8] __attribute__((aligned(64)));
    TexHeader head;
    unsigned int tex[38];
    unsigned int *clutList;
    unsigned int *clutCall;
    unsigned int *texList;
    unsigned int clutData;
    unsigned int image;
    CInfo() {}
};
}
}

using namespace RRBios::TextureManager;

int TextureInfoAlloc(unsigned int n);
void TextureInfoFree(void);
void TextureInfoClear(void);
CInfo *TextureInfoFind(unsigned int id);
CInfo *TextureInfoAdd(unsigned int id);
int TextureInfoRemove(unsigned int id);
void TextureInfoBuild(CInfo *info, TexHeader *h);
void TextureInfoSetClut(CInfo *info, unsigned int fmt, unsigned int num, int a);
void TextureInfoSetImage(CInfo *info, unsigned int format, int w, int h, int a);
int AllocTextureIds(int n);
int AddAreaTexture(int area, int id);
void ClearAreaTextures(int area);
int GetAreaTexture(int area, int i);
int AreaTextureCount(int area);
TexFile *TextureFileHeader(void *file);
TexHeader *TextureFileEntry(void *file, int i);
void RelocateTextureHeader(TexHeader *h);
void CallTextureLists(CInfo *info);
void SendFileTexture(TexHeader *h);
int UploadTexture(TexHeader *h, unsigned int *clutPos, unsigned int *pos, unsigned int end);

unsigned int g_paletteStart;
unsigned int g_paletteFill;
unsigned int g_areaStart[3];
unsigned int g_areaFill[3];
unsigned int g_areaEnd[3];

/* @draft 0x022c30 us f_022c30
   WHAT IT DOES: Sets up texture memory for n textures: the start and fill point of the palette
   area and of texture areas 1 and 2 in video memory (area 1 from 0xcc000, area 2 from
   0x154000, both ending at 0x1fe000), the info store and the id lists. Returns 1 on success.
   Remaining: no order of eight plain statements (all 1440 tried) gives retail's. The chained
   assignments (handbook rows 76/224) give retail's value registers (a1, t1, t2; 22 -> 12
   words); left: the order of the six area stores (ours 1f8[1], 210[1], 204[2], 204[1],
   1f8[2], 210[2]; retail 204[2], 210[2], 1f8[2], 1f8[1], 204[1], 210[1]) and the array
   address registers (204/210 swapped between a3 and a2). */
int f_022c30(int n)
{
    unsigned int base = (unsigned int)sceGeEdramGetAddr();
    unsigned int a = base + 0xcc000;
    unsigned int e = a + 0x132000;
    unsigned int b = base + 0x154000;
    g_areaFill[2] = g_areaStart[2] = b;
    g_areaEnd[2] = e;
    g_areaStart[1] = g_areaFill[1] = a;
    g_areaEnd[1] = e;
    g_paletteFill = g_paletteStart = base + 960;
    if (!TextureInfoAlloc(n))
        return 0;
    return AllocTextureIds(n) != 0;
}

/* @implements 0x022ce4 us _Z16FreeTextureStorev
   WHAT IT DOES: Frees the texture info store. */
void FreeTextureStore(void)
{
    TextureInfoFree();
}

/* @implements 0x022d00 us _Z16EnterTextureFilePvi
   WHAT IT DOES: Enters every texture of a texture file that is not loaded yet, without copying
   it to video memory: optionally renumbers the textures from the given id, relocates each
   header and builds its command lists over the file's own pixels. Returns the file, or 0. */
void *EnterTextureFile(void *file, int id)
{
    TexFile *f = TextureFileHeader(file);
    if (!f)
        return 0;
    int i;
    for (i = 0; i < f->count; i++) {
        TexHeader *e = TextureFileEntry(file, i);
        if (id) {
            e->id = id;
            id++;
        }
        CInfo *info = TextureInfoFind(e->id);
        if (info == 0) {
            info = TextureInfoAdd(e->id);
            RelocateTextureHeader(e);
            info->clutData = e->clutOfs;
            info->image = e->image;
            TextureInfoBuild(info, e);
        }
    }
    return file;
}

/* @implements 0x022de4 us _Z20LoadTexturesIntoAreaiPvi
   WHAT IT DOES: Loads every texture of a texture file that is not loaded yet into a texture
   area: optionally renumbers them from the given id, records each id in the area's list,
   enters it in the info store, copies its pixels (and, for areas 0 and 1, its palette to the
   palette area) to video memory and builds its command lists. Returns the file, or 0. */
void *LoadTexturesIntoArea(int area, void *file, int id)
{
    TexFile *f = TextureFileHeader(file);
    if (!f)
        return 0;
    int i;
    for (i = 0; i < f->count; i++) {
        TexHeader *e = TextureFileEntry(file, i);
        if (id) {
            e->id = id;
            id++;
        }
        if (TextureInfoFind(e->id) == 0) {
            AddAreaTexture(area, e->id);
            CInfo *info = TextureInfoAdd(e->id);
            RelocateTextureHeader(e);
            if (area < 2)
                UploadTexture(e, &g_paletteFill, &g_areaFill[area], g_areaEnd[area]);
            else
                UploadTexture(e, 0, &g_areaFill[area], g_areaEnd[area]);
            info->clutData = e->clutOfs;
            info->image = e->image;
            TextureInfoBuild(info, e);
        }
    }
    return file;
}

/* @implements 0x022f54 us _Z14ReservePaletteiijj
   WHAT IT DOES: Reserves room for a palette of n colours (32 or 16 bit) at the fill point of a
   texture area under a new id, and builds its load list. Returns the record, or 0 if the id is
   taken. */
CInfo *ReservePalette(int area, int id, unsigned int fmt, unsigned int n)
{
    CInfo *info = TextureInfoFind(id);
    if (info != 0)
        return 0;
    AddAreaTexture(area, id);
    unsigned int size = n * 4;
    info = TextureInfoAdd(id);
    if (fmt == 3) {
        n = (n + 7) >> 3;
    } else {
        size = n * 2;
        n = (n + 15) >> 4;
    }
    unsigned int *pos = &g_areaFill[area];
    info->clutData = *pos;
    TextureInfoSetClut(info, fmt, n, *pos);
    *pos += size;
    return info;
}

/* @implements 0x023038 us _Z14AddVramTexturejiiji
   WHAT IT DOES: Enters a texture that already sits in video memory (format, size, offset in
   video memory) under a new id and builds its select list. Returns the record, or 0 if the id
   is taken. */
CInfo *AddVramTexture(unsigned int fmt, int w, int h, unsigned int ofs, int id)
{
    CInfo *info = TextureInfoFind(id);
    if (info != 0)
        return 0;
    info = TextureInfoAdd(id);
    ofs += (unsigned int)sceGeEdramGetAddr();
    info->image = ofs;
    TextureInfoSetImage(info, fmt, w, h, ofs);
    return info;
}

/* @implements 0x0230e0 us _Z19RelocateTextureFilePv
   WHAT IT DOES: Relocates every texture header of a texture file. Returns the file, or 0. */
void *RelocateTextureFile(void *file)
{
    TexFile *f = TextureFileHeader(file);
    if (!f)
        return 0;
    int i;
    for (i = 0; i < f->count; i++)
        RelocateTextureHeader(TextureFileEntry(file, i));
    return file;
}

/* @implements 0x023158 us _Z13SelectTexturei
   WHAT IT DOES: Makes the GE run the palette and select lists of the texture with the given id.
   Returns its record, or 0 if it is not loaded. */
CInfo *SelectTexture(int id)
{
    CInfo *info = TextureInfoFind(id);
    if (!info)
        return 0;
    CallTextureLists(info);
    return info;
}

/* @implements 0x023198 us _Z15SendTextureToGePvi
   WHAT IT DOES: Sends texture i of a texture file to the GE directly from the file. Returns its
   header. */
TexHeader *SendTextureToGe(void *file, int i)
{
    TexHeader *e = TextureFileEntry(file, i);
    SendFileTexture(e);
    return e;
}

/* @implements 0x0231c8 us _Z15DropTextureFilePv
   WHAT IT DOES: Drops every texture of a texture file. Returns 0 as soon as one is not
   loaded. */
int DropTextureFile(void *file)
{
    int i = 0;
    TexFile *f = TextureFileHeader(file);
    for (; i < f->count;) {
        TexHeader *e = TextureFileEntry(file, i);
        i++;
        if (TextureInfoRemove(e->id) != 1)
            return 0;
    }
    return 1;
}

/* @implements 0x023250 us _Z14ReleaseTexturei
   WHAT IT DOES: Drops the texture with the given id. */
int ReleaseTexture(int id)
{
    return TextureInfoRemove(id);
}

/* @implements 0x02326c us _Z18ReleaseTextureAreai
   WHAT IT DOES: Empties a texture area: drops every texture recorded in it, clears its id list
   and rewinds its fill point and the palette area's. Returns 0 if the area is empty or a
   texture is missing. */
int ReleaseTextureArea(int area)
{
    int n = AreaTextureCount(area);
    if (n == 0)
        return 0;
    int i;
    for (i = 0; i < n; i++)
        if (!TextureInfoRemove(GetAreaTexture(area, i)))
            return 0;
    ClearAreaTextures(area);
    g_paletteFill = g_paletteStart;
    g_areaFill[area] = g_areaStart[area];
    return 1;
}

/* @implements 0x023324 us _Z14ForgetTexturesv
   WHAT IT DOES: Forgets every texture. */
void ForgetTextures(void)
{
    TextureInfoClear();
}
