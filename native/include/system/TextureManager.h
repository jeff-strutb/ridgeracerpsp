/* TextureManager.h: the textures the game has loaded, found by number, and the files they come in.
 * (src/rrbios/: TextureManager, TextureInfo, TextureLists, TextureUpload.)
 *
 * The original copies textures into video memory and builds a small command list for each. Here an
 * entry points at the texture where it lies in the data, and what remains is the bookkeeping: which
 * numbers are loaded, in which of the three areas, and which palette each is shown with. */
#ifndef SYSTEM_TEXTUREMANAGER_H
#define SYSTEM_TEXTUREMANAGER_H

#include "rr/rr_gfx.h"
#include "rr/rr_types.h"

/* A texture file (Tex, SwgTex, the pictures; root of RR_KIND_TEXTURES). A pack file of texture
   files (TexVram, TexMem) becomes one TexFile with the textures of all its entries in order. */
typedef struct TexFile {
    int32_t count;
    GfxTexture *tex;                    /* count of them, one after another */
} TexFile;

/* The pictures of a menu movie (SwgTex, TextTex): a texture file for each of some slots of the movie's
   texture table (SwgPlayer.textures). They are of RR_KIND_TEXTURES too, but this is their root. */
typedef struct TexPackEntry {
    int32_t slot;
    TexFile *file;
} TexPackEntry;
typedef struct TexPack {
    int32_t count;
    TexPackEntry *entry;
} TexPack;

/* A loaded texture (RRBios::TextureManager::CInfo). */
typedef struct CInfo {
    uint32_t id;
    GfxTexture *tex;                    /* NULL: only a palette, or a picture the game draws */
    const GfxTarget *target;            /* the picture the game draws, NULL otherwise */
    GfxPalette *pal;                    /* the palette to show it with instead of tex->pal; NULL: tex->pal
                                           as it is then (the car's paint changes that one) */
    GfxPalette *own;                    /* a palette of the entry's own (ReservePalette, WriteClutRamp),
                                           freed with it; NULL: none */
    uint16_t w, h;
} CInfo;

/* ---- the front end ---- */
enum { TEX_AREAS = 3 };                 /* 0 kept, 1 the race, 2 the menus */

int  InitTextureMemory(int n);          /* room for n textures; 1 on success */
void FreeTextureStore(void);
/* Enter the textures of a file that are not loaded yet; the second also notes them in an area. With
   id not 0 the file's textures are first numbered from id. Both return the file, or NULL. */
TexFile *EnterTextureFile(TexFile *file, int id);
TexFile *LoadTexturesIntoArea(int area, TexFile *file, int id);
/* A new entry that is only a palette of n colours, for the caller to fill (info->own; add 1 to its
   version after changing it). fmt is the format its colours are rounded to: 0 5650, 1 5551, 2 4444,
   3 8888. NULL: the number is taken. */
CInfo *ReservePalette(int area, int id, uint32_t fmt, uint32_t n);
/* A new entry for a picture the game draws itself. NULL: the number is taken. */
CInfo *AddVramTexture(const GfxTarget *target, int w, int h, int id);
TexFile *RelocateTextureFile(TexFile *file);            /* nothing to do: returns the file */
CInfo *SelectTexture(int id);                           /* selects it in gfx_frame(); NULL: not loaded */
GfxTexture *SendTextureToGe(TexFile *file, int i);      /* selects texture i in gfx_frame() */
int  DropTextureFile(TexFile *file);
int  ReleaseTexture(int id);
int  ReleaseTextureArea(int area);
void ForgetTextures(void);

/* ---- the store ---- */
int    TextureInfoAlloc(uint32_t n);
void   TextureInfoFree(void);
void   TextureInfoClear(void);
CInfo *TextureInfoFind(uint32_t id);                    /* NULL: not loaded */
CInfo *TextureInfoAdd(uint32_t id);                     /* NULL: already there */
int    TextureInfoRemove(uint32_t id);
void   TextureInfoBuild(CInfo *info, GfxTexture *t);
void   TextureInfoSetClut(CInfo *info, uint32_t fmt, uint32_t num, GfxPalette *pal);
void   TextureInfoSetImage(CInfo *info, const GfxTarget *target, int w, int h);
/* The name most of the game knows TextureInfoFind by. */
static inline CInfo *FindTextureInfo(uint32_t id) { return TextureInfoFind(id); }

/* ---- the areas ---- */
int  AllocTextureIds(int n);
void FreeTextureIds(void);
int  AddAreaTexture(uint32_t area, int id);
void RemoveAreaTexture(uint32_t area, int id);
void ClearAreaTextures(uint32_t area);
void ClearAllAreas(void);
int  GetAreaTexture(uint32_t area, uint32_t i);         /* -1: there is none */
int  AreaTextureCount(uint32_t area);

/* ---- a file's textures, and selecting them ---- */
TexFile *TextureFileHeader(TexFile *file);
GfxTexture *TextureFileEntry(TexFile *file, int i);
void WriteTextureSelect(const CInfo *info, GfxList *l);         /* the texture with its palette */
void ForgetLastTexture(void);
void WriteTextureSelectCached(const CInfo *info, GfxList *l);   /* unless it was the last one */
void CallTextureLists(const CInfo *info);                       /* the same in gfx_frame() */
void SendFileTexture(GfxTexture *t);

/* A palette word of a format as a colour. */
static inline GfxColor TexColor(uint32_t fmt, uint32_t c)
{
    uint32_t r, g, b;

    switch (fmt) {
    case 0:
        r = c & 31, g = c >> 5 & 63, b = c >> 11 & 31;
        return GFX_RGBA(r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2, 255);
    case 1:
        r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31;
        return GFX_RGBA(r << 3 | r >> 2, g << 3 | g >> 2, b << 3 | b >> 2, (c >> 15 & 1) * 255);
    case 2:
        return GFX_RGBA((c & 15) * 17, (c >> 4 & 15) * 17, (c >> 8 & 15) * 17, (c >> 12 & 15) * 17);
    default:
        return c;
    }
}

#endif
