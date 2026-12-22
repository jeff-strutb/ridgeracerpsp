/* TextureManager.c: loading the textures of a file and dropping them again, by file, by number or by area.
 *
 * A texture stays where it lies in the game's data, so an area here is only the list of what is dropped
 * together. */
#include <stdlib.h>
#include "system/TextureManager.h"

/* @from 0x022c30 */
int InitTextureMemory(int n)
{
    if (!TextureInfoAlloc((uint32_t)n))
        return 0;
    return AllocTextureIds(n) != 0;
}

/* @from 0x022ce4 */
void FreeTextureStore(void)
{
    TextureInfoFree();
}

/* The textures of a file that are not loaded yet. area -1: no area takes note of them. */
static TexFile *enter_file(int area, TexFile *file, int id)
{
    TexFile *f = TextureFileHeader(file);

    if (!f)
        return NULL;
    for (int i = 0; i < f->count; i++) {
        GfxTexture *t = TextureFileEntry(file, i);

        if (id) {
            t->id = (uint32_t)id;
            id++;
        }
        if (TextureInfoFind(t->id))
            continue;
        if (area >= 0)
            AddAreaTexture((uint32_t)area, (int)t->id);
        TextureInfoBuild(TextureInfoAdd(t->id), t);
    }
    return file;
}

/* @from 0x022d00 */
TexFile *EnterTextureFile(TexFile *file, int id)
{
    return enter_file(-1, file, id);
}

/* @from 0x022de4 */
TexFile *LoadTexturesIntoArea(int area, TexFile *file, int id)
{
    return enter_file(area, file, id);
}

/* @from 0x022f54 */
CInfo *ReservePalette(int area, int id, uint32_t fmt, uint32_t n)
{
    CInfo *info;

    if (TextureInfoFind((uint32_t)id))
        return NULL;
    AddAreaTexture((uint32_t)area, id);
    info = TextureInfoAdd((uint32_t)id);
    info->own = calloc(1, sizeof *info->own);
    if (!info->own)
        abort();
    TextureInfoSetClut(info, fmt, n, info->own);
    return info;
}

/* @from 0x023038 */
CInfo *AddVramTexture(const GfxTarget *target, int w, int h, int id)
{
    CInfo *info;

    if (TextureInfoFind((uint32_t)id))
        return NULL;
    info = TextureInfoAdd((uint32_t)id);
    TextureInfoSetImage(info, target, w, h);
    return info;
}

/* @from 0x0230e0 */
TexFile *RelocateTextureFile(TexFile *file)
{
    return TextureFileHeader(file);
}

/* @from 0x023158 */
CInfo *SelectTexture(int id)
{
    CInfo *info = TextureInfoFind((uint32_t)id);

    if (!info)
        return NULL;
    CallTextureLists(info);
    return info;
}

/* @from 0x023198 */
GfxTexture *SendTextureToGe(TexFile *file, int i)
{
    GfxTexture *t = TextureFileEntry(file, i);

    SendFileTexture(t);
    return t;
}

/* @from 0x0231c8
   Stops with 0 at the first texture that is not loaded. */
int DropTextureFile(TexFile *file)
{
    TexFile *f = TextureFileHeader(file);

    for (int i = 0; i < f->count; i++)
        if (TextureInfoRemove(TextureFileEntry(file, i)->id) != 1)
            return 0;
    return 1;
}

/* @from 0x023250 */
int ReleaseTexture(int id)
{
    return TextureInfoRemove((uint32_t)id);
}

/* @from 0x02326c
   0: the area is empty, or one of its textures was dropped already, which leaves the rest of them. */
int ReleaseTextureArea(int area)
{
    int n = AreaTextureCount((uint32_t)area);

    if (n == 0)
        return 0;
    for (int i = 0; i < n; i++)
        if (!TextureInfoRemove((uint32_t)GetAreaTexture((uint32_t)area, (uint32_t)i)))
            return 0;
    ClearAreaTextures((uint32_t)area);
    return 1;
}

/* @from 0x023324 */
void ForgetTextures(void)
{
    TextureInfoClear();
}
